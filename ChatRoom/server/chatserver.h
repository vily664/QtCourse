#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTcpServer>
#include <QThreadPool>

class ChatSession;

// 只为拿到原始 socket 描述符而特化：incomingConnection 直接交付描述符，
// 避免在主线程里创建 QTcpSocket 再跨线程传递对象（对象线程归属会变乱）。
class ChatTcpServer : public QTcpServer
{
    Q_OBJECT
public:
    explicit ChatTcpServer(QObject *parent = nullptr) : QTcpServer(parent) {}

signals:
    void descriptorReady(qintptr descriptor);

protected:
    void incomingConnection(qintptr socketDescriptor) override
    {
        emit descriptorReady(socketDescriptor);
    }
};

/*!
 * \brief 聊天室服务器核心：监听、会话管理、广播、私聊中转。
 *
 * 本类对象始终运行在主线程（GUI 线程），用户列表 m_users 因此不需要加锁；
 * 网络收发交给 ChatSession 所在的工作线程，跨线程只走信号槽。
 */
class ChatServer : public QObject
{
    Q_OBJECT
public:
    explicit ChatServer(QObject *parent = nullptr);
    ~ChatServer() override;

    bool start(quint16 port, QString *error);
    void stop();
    bool isListening() const { return m_tcpServer.isListening(); }
    quint16 port() const { return m_port; }

    QStringList userNames() const;
    int connectionCount() const { return m_sessions.size(); }
    int peakConnections() const { return m_peak; }
    int poolMaxThreads() const { return m_pool.maxThreadCount(); }
    QString logFilePath() const { return m_logPath; }

signals:
    void logLine(const QString &line);
    void usersChanged(const QStringList &users);
    void statusChanged(bool listening, quint16 port);
    void statisticsChanged();

private slots:
    void onNewDescriptor(qintptr descriptor);
    void onAuthorized(ChatSession *session, const QString &name);
    void onPacket(ChatSession *session, const QJsonObject &packet);
    void onSessionFinished(ChatSession *session, const QString &reason);

private:
    void log(const QString &text);                          // 主线程日志（写文件 + 发信号）
    void broadcast(const QJsonObject &packet, ChatSession *except = nullptr);
    void broadcastUsers();
    void removeSession(ChatSession *session);
    void shutdownAll(const QString &reason);

    ChatTcpServer m_tcpServer;
    QThreadPool m_pool;
    QList<ChatSession *> m_sessions;
    QHash<QString, ChatSession *> m_users;                  // 昵称 -> 会话
    QSet<ChatSession *> m_quitting;                         // 已发送 logout 的会话
    int m_peak = 0;
    int m_connectionSeq = 0;
    quint16 m_port = 0;
    QString m_logPath;
};

#endif // CHATSERVER_H