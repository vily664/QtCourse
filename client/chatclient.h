#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include <QByteArray>
#include <QJsonObject>
#include <QObject>
#include <QString>

class QTcpSocket;

/*!
 * \brief 客户端网络层。
 *
 * 客户端只有一条连接，因此直接使用 QTcpSocket 的异步信号（readyRead/connected/
 * disconnected），不阻塞界面线程，也不需要额外开线程；
 * 这与服务器端“每连接一个工作线程”形成对比，正好可以在报告里说明两种做法。
 */
class ChatClient : public QObject
{
    Q_OBJECT
public:
    enum State {
        Disconnected,
        Connecting,
        LoggingIn,
        Online
    };
    Q_ENUM(State)

    explicit ChatClient(QObject *parent = nullptr);
    ~ChatClient() override;

    void connectToServer(const QString &host, quint16 port, const QString &name);
    void disconnectFromServer();
    void sendChat(const QString &text);
    void sendPrivate(const QString &to, const QString &text);

    // 模拟“客户端异常断开”（直接 abort，不发 FIN），用于异常场景测试与演示
    void abortConnection();

    State state() const { return m_state; }
    bool isOnline() const { return m_state == Online; }
    QString userName() const { return m_name; }
    QString serverAddress() const;

signals:
    void stateChanged(ChatClient::State state, const QString &detail);
    void packetReceived(const QJsonObject &packet);
    void errorOccurred(const QString &text);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onSocketError();

private:
    void setState(State state, const QString &detail);
    void sendPacket(const QJsonObject &packet);

    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;
    QString m_host;
    quint16 m_port = 0;
    QString m_name;
    State m_state = Disconnected;
};

#endif // CHATCLIENT_H