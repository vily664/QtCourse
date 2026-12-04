#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QMainWindow>

class ChatServer;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

/*! 服务器端界面：启动/停止、在线用户、运行日志、连接统计。 */
class ServerWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit ServerWindow(QWidget *parent = nullptr);
    ~ServerWindow() override;

    ChatServer *server() const { return m_server; }
    void startListening(quint16 port);        // 供测试/演示脚本直接调用
    void stopListening();

private slots:
    void toggleServer();
    void appendLog(const QString &line);
    void refreshUsers(const QStringList &users);
    void onStatusChanged(bool listening, quint16 port);
    void refreshStatistics();

private:
    void buildUi();
    void applyStyle();

    ChatServer *m_server = nullptr;
    QSpinBox *m_portBox = nullptr;
    QPushButton *m_toggleButton = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_userCountLabel = nullptr;
    QListWidget *m_userList = nullptr;
    QPlainTextEdit *m_logView = nullptr;
    QLabel *m_statLabel = nullptr;
};

#endif // SERVERWINDOW_H