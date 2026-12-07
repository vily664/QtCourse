#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QMainWindow>

class ChatClient;
class QJsonObject;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTextBrowser;

/*! 客户端界面：连接、用户列表、聊天记录、群发与私聊。 */
class ClientWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit ClientWindow(const QString &nickName = QString(), QWidget *parent = nullptr);
    ~ClientWindow() override;

    ChatClient *client() const { return m_client; }

    // 供测试/演示脚本调用
    void connectAs(const QString &host, quint16 port, const QString &nick);
    void sendText(const QString &text);
    void choosePrivateTarget(const QString &target);

private slots:
    void toggleConnection();
    void onStateChanged(int state, const QString &detail);
    void onPacket(const QJsonObject &packet);
    void onSocketError(const QString &text);
    void onUserActivated();
    void sendMessage();
    void clearPrivateTarget();

private:
    void buildUi();
    void applyStyle();
    void appendBlock(const QString &html, bool centered, const QString &background = QString());
    void appendSystem(const QString &text, const QString &color = QStringLiteral("#64748b"));
    void appendChat(const QString &from, const QString &text, const QString &time, bool self);
    void appendPrivate(const QString &from, const QString &to, const QString &text,
                       const QString &time, bool self);
    void refreshUsers(const QStringList &users);
    void updateButtons();

    ChatClient *m_client = nullptr;
    QLineEdit *m_hostEdit = nullptr;
    QSpinBox *m_portBox = nullptr;
    QLineEdit *m_nickEdit = nullptr;
    QPushButton *m_connectButton = nullptr;
    QLabel *m_stateLabel = nullptr;
    QListWidget *m_userList = nullptr;
    QLabel *m_userCountLabel = nullptr;
    QTextBrowser *m_chatView = nullptr;
    QLabel *m_privateLabel = nullptr;
    QPushButton *m_clearPrivateButton = nullptr;
    QPlainTextEdit *m_input = nullptr;
    QPushButton *m_sendButton = nullptr;

    QString m_privateTarget;
};

#endif // CLIENTWINDOW_H