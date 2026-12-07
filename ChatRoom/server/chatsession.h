#ifndef CHATSESSION_H
#define CHATSESSION_H

#include <QByteArray>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QThreadPool>

#include <atomic>

class QTcpSocket;

/*!
 * \brief 一条客户端连接（会话）。
 *
 * 线程模型说明（实验报告需要）：
 *  - ChatSession 对象本身创建在服务器主线程，归属主线程；
 *  - 真正的 QTcpSocket 在 QThreadPool 的工作线程里创建并驱动（runSocket()），
 *    因此 socket 的所有读写都只发生在该工作线程内，不会跨线程直接操作；
 *  - 主线程要发数据时只 emit outbound()，工作线程里以 QueuedConnection 接收并写 socket；
 *  - 工作线程读完数据后 emit packetReceived()，服务器（主线程）以 QueuedConnection 接收，
 *    这样用户列表等共享数据只被主线程修改，天然避免了数据竞争。
 */
class ChatSession : public QObject
{
    Q_OBJECT
public:
    ChatSession(qintptr descriptor, const QString &tag, QThreadPool *pool, QObject *parent = nullptr);
    ~ChatSession() override;

    qintptr descriptor() const { return m_descriptor; }
    QString tag() const { return m_tag; }            // 例如 "连接#3"，登录前用于日志
    QString name() const { return m_name; }
    void setName(const QString &name) { m_name = name; }
    bool isAuthorized() const { return !m_name.isEmpty(); }

    void start();                                     // 提交到线程池执行
    void sendLine(const QByteArray &line);            // 线程安全：主线程调用
    void closeSession(const QString &reason);         // 线程安全：请求正常断开
    void abortSession();                              // 线程安全：模拟异常断开（测试用）

    void runSocket();                                 // 仅由线程池调用，运行在工作线程

signals:
    void outbound(const QByteArray &line);            // 主线程 -> 工作线程
    void closeRequested(const QString &reason);
    void abortRequested();
    void authorized(ChatSession *self, const QString &name);
    void packetReceived(ChatSession *self, const QJsonObject &packet);
    void finished(ChatSession *self, const QString &reason);
    void logMessage(const QString &text);             // 工作线程日志（含线程号）

private:
    void processBuffer(QTcpSocket *socket, QByteArray &buffer);
    QString threadTag() const;

    qintptr m_descriptor;
    QString m_tag;
    QString m_name;                                   // 仅主线程访问
    QThreadPool *m_pool;
    std::atomic_bool m_finished;                      // 防止重复上报断开
};

#endif // CHATSESSION_H