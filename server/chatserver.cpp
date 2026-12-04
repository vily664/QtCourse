#include "chatserver.h"
#include "chatsession.h"
#include "protocol.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QHostAddress>
#include <QTextStream>
#include <QThread>

ChatServer::ChatServer(QObject *parent)
    : QObject(parent)
{
    // 线程池上限：并发会话数受它约束，超出则排队等待线程
    m_pool.setMaxThreadCount(qBound(8, QThread::idealThreadCount() * 4, 32));

    connect(&m_tcpServer, &ChatTcpServer::descriptorReady,
            this, &ChatServer::onNewDescriptor);

    // 日志目录：可执行文件同级的 logs/
    QDir dir(QCoreApplication::applicationDirPath());
    dir.mkpath(QStringLiteral("logs"));
    m_logPath = dir.absoluteFilePath(QStringLiteral("logs/server-%1.log")
                                         .arg(QDateTime::currentDateTime()
                                                  .toString(QStringLiteral("yyyyMMdd-HHmmss"))));
}

ChatServer::~ChatServer()
{
    stop();
    m_pool.waitForDone(2000);
}

bool ChatServer::start(quint16 port, QString *error)
{
    if (m_tcpServer.isListening())
        return true;

    if (!m_tcpServer.listen(QHostAddress::Any, port)) {
        if (error)
            *error = m_tcpServer.errorString();
        return false;
    }

    m_port = m_tcpServer.serverPort();
    log(QStringLiteral("服务器启动，监听 0.0.0.0:%1，线程池上限 %2 个线程")
            .arg(m_port)
            .arg(m_pool.maxThreadCount()));
    log(QStringLiteral("日志文件：%1").arg(m_logPath));
    emit statusChanged(true, m_port);
    emit statisticsChanged();
    return true;
}

void ChatServer::stop()
{
    if (!m_tcpServer.isListening())
        return;

    m_tcpServer.close();
    log(QStringLiteral("服务器已停止监听，端口 %1 释放").arg(m_port));
    shutdownAll(QStringLiteral("服务器已关闭"));
    emit statusChanged(false, m_port);
    emit statisticsChanged();
}

QStringList ChatServer::userNames() const
{
    QStringList names = m_users.keys();
    names.sort(Qt::CaseInsensitive);
    return names;
}

void ChatServer::onNewDescriptor(qintptr descriptor)
{
    ++m_connectionSeq;
    const QString tag = QStringLiteral("连接#%1").arg(m_connectionSeq);
    ChatSession *session = new ChatSession(descriptor, tag, &m_pool, this);

    // 工作线程 -> 主线程：全部排队连接，确保用户列表只在主线程被修改
    connect(session, &ChatSession::authorized, this, &ChatServer::onAuthorized,
            Qt::QueuedConnection);
    connect(session, &ChatSession::packetReceived, this, &ChatServer::onPacket,
            Qt::QueuedConnection);
    connect(session, &ChatSession::finished, this, &ChatServer::onSessionFinished,
            Qt::QueuedConnection);
    connect(session, &ChatSession::logMessage, this,
            [this](const QString &text) { log(text); }, Qt::QueuedConnection);

    m_sessions.append(session);
    if (m_sessions.size() > m_peak)
        m_peak = m_sessions.size();

    log(QStringLiteral("接受新连接 %1（描述符 %2），已提交线程池")
            .arg(tag)
            .arg(descriptor));
    emit statisticsChanged();

    session->start();
}

void ChatServer::onAuthorized(ChatSession *session, const QString &name)
{
    if (session == nullptr)
        return;

    if (m_users.contains(name)) {
        session->sendLine(Protocol::encode(
                              Protocol::makeLoginFail(QStringLiteral("昵称“%1”已被占用").arg(name))));
        session->closeSession(QStringLiteral("昵称重复"));
        log(QStringLiteral("%1 登录失败：昵称“%2”重复").arg(session->tag(), name));
        return;
    }

    session->setName(name);
    m_users.insert(name, session);
    session->sendLine(Protocol::encode(Protocol::makeLoginOk(name)));
    log(QStringLiteral("%1 登录成功，昵称“%2”，当前在线 %3 人")
            .arg(session->tag(), name)
            .arg(m_users.size()));

    broadcast(Protocol::makeSystem(QStringLiteral("%1 加入了聊天室").arg(name),
                                   Protocol::nowTime()),
              session);
    broadcastUsers();
    emit statisticsChanged();
}

void ChatServer::onPacket(ChatSession *session, const QJsonObject &packet)
{
    if (session == nullptr)
        return;

    const QString type = Protocol::typeOf(packet);

    if (!Protocol::isClientRequest(packet)) {
        session->sendLine(Protocol::encode(
                              Protocol::makeError(QStringLiteral("未知报文类型：%1").arg(type))));
        return;
    }

    // 未登录前只接受 login
    if (!session->isAuthorized()) {
        if (type != QLatin1String("login")) {
            session->sendLine(Protocol::encode(
                                  Protocol::makeError(QStringLiteral("请先登录再发送消息"))));
            session->closeSession(QStringLiteral("未登录"));
            return;
        }

        const QString name = packet.value(QStringLiteral("name")).toString().trimmed();
        if (name.isEmpty() || name.size() > 20) {
            session->sendLine(Protocol::encode(
                                  Protocol::makeLoginFail(QStringLiteral("昵称长度需为 1~20 个字符"))));
            session->closeSession(QStringLiteral("昵称非法"));
            return;
        }
        onAuthorized(session, name);
        return;
    }

    const QString from = session->name();

    if (type == QLatin1String("chat")) {
        const QString text = packet.value(QStringLiteral("text")).toString().trimmed();
        if (text.isEmpty())
            return;
        const QString time = Protocol::nowTime();
        // 广播：包括发送者在内的所有在线用户都收到同一份回显，保证顺序与内容一致
        broadcast(Protocol::makeChatEcho(from, text, time));
        log(QStringLiteral("广播 [%1] %2").arg(from, text));
    } else if (type == QLatin1String("private")) {
        const QString to = packet.value(QStringLiteral("to")).toString().trimmed();
        const QString text = packet.value(QStringLiteral("text")).toString().trimmed();
        if (text.isEmpty() || to.isEmpty())
            return;

        ChatSession *target = m_users.value(to, nullptr);
        if (target == nullptr) {
            session->sendLine(Protocol::encode(Protocol::makeError(
                                  QStringLiteral("用户“%1”当前不在线").arg(to))));
            log(QStringLiteral("私聊失败 [%1]->[%2]：目标不在线").arg(from, to));
            return;
        }

        const QString time = Protocol::nowTime();
        target->sendLine(Protocol::encode(
                             Protocol::makePrivateEcho(from, to, text, time, false)));
        session->sendLine(Protocol::encode(
                              Protocol::makePrivateEcho(from, to, text, time, true)));
        log(QStringLiteral("私聊 [%1]->[%2] %3").arg(from, to, text));
    } else if (type == QLatin1String("list")) {
        session->sendLine(Protocol::encode(Protocol::makeUsers(userNames())));
    } else if (type == QLatin1String("logout")) {
        log(QStringLiteral("[%1] 主动退出").arg(from));
        m_quitting.insert(session);        // 标记为正常退出，断开原因以此为准
        session->closeSession(QStringLiteral("客户端主动退出"));
    }
}

void ChatServer::onSessionFinished(ChatSession *session, const QString &reason)
{
    if (session == nullptr)
        return;

    const QString name = session->name();
    // 主动 logout 的会话以“客户端主动退出”记录，避免显示成网络异常
    const QString detail = m_quitting.remove(session) ? QStringLiteral("客户端主动退出") : reason;

    if (!name.isEmpty() && m_users.value(name) == session) {
        m_users.remove(name);
        log(QStringLiteral("[%1] 离线（%2），当前在线 %3 人")
                .arg(name, detail)
                .arg(m_users.size()));
        broadcast(Protocol::makeSystem(QStringLiteral("%1 离开了聊天室").arg(name),
                                       Protocol::nowTime()));
        broadcastUsers();
    } else {
        log(QStringLiteral("%1 断开（%2），未完成登录").arg(session->tag(), detail));
    }

    removeSession(session);
    emit statisticsChanged();
}

void ChatServer::removeSession(ChatSession *session)
{
    m_sessions.removeAll(session);
    session->deleteLater();       // 保证不会在信号发射过程中被 delete
}

void ChatServer::broadcast(const QJsonObject &packet, ChatSession *except)
{
    const QByteArray line = Protocol::encode(packet);
    int sent = 0;
    for (ChatSession *session : qAsConst(m_sessions)) {
        if (session == except || !session->isAuthorized())
            continue;
        session->sendLine(line);
        ++sent;
    }
    if (packet.value(QStringLiteral("type")).toString() == QLatin1String("chat"))
        log(QStringLiteral("广播完成，投递 %1 个会话").arg(sent));
}

void ChatServer::broadcastUsers()
{
    const QStringList names = userNames();
    const QByteArray line = Protocol::encode(Protocol::makeUsers(names));
    for (ChatSession *session : qAsConst(m_sessions)) {
        if (session->isAuthorized())
            session->sendLine(line);
    }
    emit usersChanged(names);
}

void ChatServer::shutdownAll(const QString &reason)
{
    const QList<ChatSession *> snapshot = m_sessions;
    m_users.clear();
    for (ChatSession *session : snapshot) {
        session->sendLine(Protocol::encode(Protocol::makeSystem(reason, Protocol::nowTime())));
        session->closeSession(reason);
    }
    emit usersChanged(QStringList());
}

void ChatServer::log(const QString &text)
{
    const QString line = QStringLiteral("[%1] %2")
                             .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz")),
                                  text);
    emit logLine(line);

    QFile file(m_logPath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        QTextStream stream(&file);
        stream.setCodec("UTF-8");
        stream << line << '\n';
    }
}