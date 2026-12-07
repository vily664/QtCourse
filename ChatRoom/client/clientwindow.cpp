#include "clientwindow.h"

#include "chatclient.h"
#include "protocol.h"

#include <QColor>
#include <QDateTime>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShortcut>
#include <QScrollBar>
#include <QSpinBox>
#include <QSplitter>
#include <QStatusBar>
#include <QTextBlockFormat>
#include <QTextBrowser>
#include <QTextCursor>
#include <QTextDocument>
#include <QVBoxLayout>

ClientWindow::ClientWindow(const QString &nickName, QWidget *parent)
    : QMainWindow(parent)
{
    m_client = new ChatClient(this);
    buildUi();
    applyStyle();

    if (!nickName.isEmpty())
        m_nickEdit->setText(nickName);

    connect(m_client, &ChatClient::stateChanged, this, [this](ChatClient::State state, const QString &detail) {
        onStateChanged(static_cast<int>(state), detail);
    });
    connect(m_client, &ChatClient::packetReceived, this, &ClientWindow::onPacket);
    connect(m_client, &ChatClient::errorOccurred, this, &ClientWindow::onSocketError);

    onStateChanged(static_cast<int>(ChatClient::Disconnected), QString());
    refreshUsers(QStringList());
}

ClientWindow::~ClientWindow() = default;

void ClientWindow::buildUi()
{
    setWindowTitle(QStringLiteral("多用户聊天室 · 客户端"));
    resize(820, 600);

    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(14, 12, 14, 10);
    root->setSpacing(10);

    // ---- 连接条 ----
    auto *connBox = new QGroupBox(QStringLiteral("连接设置"), central);
    auto *connLayout = new QHBoxLayout(connBox);
    connLayout->setContentsMargins(12, 8, 12, 10);
    connLayout->setSpacing(8);

    m_hostEdit = new QLineEdit(QStringLiteral("127.0.0.1"), connBox);
    m_hostEdit->setFixedWidth(120);
    m_portBox = new QSpinBox(connBox);
    m_portBox->setRange(1024, 65535);
    m_portBox->setValue(Protocol::kDefaultPort);
    m_portBox->setFixedWidth(90);
    m_nickEdit = new QLineEdit(connBox);
    m_nickEdit->setPlaceholderText(QStringLiteral("昵称"));
    m_nickEdit->setMaxLength(20);
    m_nickEdit->setFixedWidth(120);

    m_connectButton = new QPushButton(QStringLiteral("连接"), connBox);
    m_connectButton->setObjectName(QStringLiteral("primaryButton"));
    m_connectButton->setMinimumWidth(96);

    m_stateLabel = new QLabel(connBox);
    m_stateLabel->setObjectName(QStringLiteral("statusLabel"));

    connLayout->addWidget(new QLabel(QStringLiteral("服务器"), connBox));
    connLayout->addWidget(m_hostEdit);
    connLayout->addWidget(new QLabel(QStringLiteral("端口"), connBox));
    connLayout->addWidget(m_portBox);
    connLayout->addWidget(new QLabel(QStringLiteral("昵称"), connBox));
    connLayout->addWidget(m_nickEdit);
    connLayout->addWidget(m_connectButton);
    connLayout->addSpacing(6);
    connLayout->addWidget(m_stateLabel, 1);

    root->addWidget(connBox);

    // ---- 中部：用户列表 + 聊天记录 ----
    auto *splitter = new QSplitter(Qt::Horizontal, central);
    splitter->setChildrenCollapsible(false);

    auto *userBox = new QGroupBox(QStringLiteral("在线用户（双击可私聊）"), splitter);
    auto *userLayout = new QVBoxLayout(userBox);
    userLayout->setContentsMargins(10, 8, 10, 10);
    m_userCountLabel = new QLabel(userBox);
    m_userCountLabel->setObjectName(QStringLiteral("hintLabel"));
    m_userList = new QListWidget(userBox);
    m_userList->setAlternatingRowColors(true);
    userLayout->addWidget(m_userCountLabel);
    userLayout->addWidget(m_userList, 1);

    auto *chatBox = new QGroupBox(QStringLiteral("聊天记录"), splitter);
    auto *chatLayout = new QVBoxLayout(chatBox);
    chatLayout->setContentsMargins(10, 8, 10, 10);
    m_chatView = new QTextBrowser(chatBox);
    m_chatView->setOpenLinks(false);
    chatLayout->addWidget(m_chatView);

    splitter->addWidget(userBox);
    splitter->addWidget(chatBox);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    splitter->setSizes(QList<int>() << 200 << 560);

    root->addWidget(splitter, 1);

    // ---- 底部：私聊提示 + 输入区 ----
    auto *bottom = new QWidget(central);
    auto *bottomLayout = new QVBoxLayout(bottom);
    bottomLayout->setContentsMargins(0, 0, 0, 0);
    bottomLayout->setSpacing(6);

    auto *targetRow = new QHBoxLayout;
    m_privateLabel = new QLabel(QStringLiteral("发送给：所有人"), bottom);
    m_privateLabel->setObjectName(QStringLiteral("targetLabel"));
    m_clearPrivateButton = new QPushButton(QStringLiteral("取消私聊"), bottom);
    m_clearPrivateButton->setVisible(false);
    m_clearPrivateButton->setFixedHeight(24);
    targetRow->addWidget(m_privateLabel);
    targetRow->addWidget(m_clearPrivateButton);
    targetRow->addStretch(1);
    bottomLayout->addLayout(targetRow);

    auto *inputRow = new QHBoxLayout;
    m_input = new QPlainTextEdit(bottom);
    m_input->setPlaceholderText(QStringLiteral("输入消息，Ctrl+Enter 发送"));
    m_input->setFixedHeight(76);
    m_sendButton = new QPushButton(QStringLiteral("发送"), bottom);
    m_sendButton->setObjectName(QStringLiteral("primaryButton"));
    m_sendButton->setFixedSize(88, 76);
    inputRow->addWidget(m_input, 1);
    inputRow->addWidget(m_sendButton);
    bottomLayout->addLayout(inputRow);

    root->addWidget(bottom);
    setCentralWidget(central);
    statusBar()->showMessage(QStringLiteral("未连接"));

    connect(m_connectButton, &QPushButton::clicked, this, &ClientWindow::toggleConnection);
    connect(m_sendButton, &QPushButton::clicked, this, &ClientWindow::sendMessage);
    connect(m_clearPrivateButton, &QPushButton::clicked, this, &ClientWindow::clearPrivateTarget);
    connect(m_userList, &QListWidget::itemDoubleClicked, this, &ClientWindow::onUserActivated);

    auto *sendShortcut = new QShortcut(QKeySequence(Qt::CTRL + Qt::Key_Return), this);
    connect(sendShortcut, &QShortcut::activated, this, &ClientWindow::sendMessage);
}

void ClientWindow::applyStyle()
{
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background: #f4f6f9; color: #1f2937; }"
        "QGroupBox { background: #ffffff; border: 1px solid #d9e0ea; border-radius: 8px;"
        "            margin-top: 14px; font-weight: 600; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 4px; color: #274472; }"
        "QPushButton { background: #e8edf5; border: 1px solid #c3cede; border-radius: 6px;"
        "              padding: 6px 14px; }"
        "QPushButton:hover { background: #dbe4f1; }"
        "QPushButton#primaryButton { background: #2563eb; color: white; border: none; font-weight: 600; }"
        "QPushButton#primaryButton:hover { background: #1d4ed8; }"
        "QPushButton#primaryButton:disabled { background: #9aa8bd; }"
        "QLineEdit, QSpinBox { background: white; border: 1px solid #cbd5e1; border-radius: 6px;"
        "                      padding: 4px 6px; }"
        "QListWidget { background: #ffffff; border: 1px solid #e1e7f0; border-radius: 6px; }"
        "QListWidget::item { padding: 7px 8px; }"
        "QListWidget::item:selected { background: #e2ecff; color: #1e3a8a; }"
        "QTextBrowser, QPlainTextEdit { background: #ffffff; border: 1px solid #e1e7f0; border-radius: 6px; }"
        "QLabel#statusLabel { font-weight: 600; padding: 3px 10px; border-radius: 10px;"
        "                     background: #eef2f7; color: #475569; }"
        "QLabel#hintLabel { color: #64748b; }"
        "QLabel#targetLabel { color: #1d4ed8; font-weight: 600; }"
        "QStatusBar { color: #475569; }"));
}

void ClientWindow::connectAs(const QString &host, quint16 port, const QString &nick)
{
    m_hostEdit->setText(host);
    m_portBox->setValue(port);
    m_nickEdit->setText(nick);
    setWindowTitle(QStringLiteral("多用户聊天室 · 客户端 - %1").arg(nick));
    m_client->connectToServer(host, port, nick);
}

void ClientWindow::sendText(const QString &text)
{
    m_input->setPlainText(text);
    sendMessage();
}

void ClientWindow::choosePrivateTarget(const QString &target)
{
    if (target.isEmpty() || target == m_client->userName()) {
        clearPrivateTarget();
        return;
    }
    m_privateTarget = target;
    m_privateLabel->setText(QStringLiteral("发送给：%1（私聊）").arg(target));
    m_privateLabel->setStyleSheet(QStringLiteral("color:#b45309;font-weight:600;"));
    m_clearPrivateButton->setVisible(true);
}

void ClientWindow::clearPrivateTarget()
{
    m_privateTarget.clear();
    m_privateLabel->setText(QStringLiteral("发送给：所有人"));
    m_privateLabel->setStyleSheet(QStringLiteral("color:#1d4ed8;font-weight:600;"));
    m_clearPrivateButton->setVisible(false);
}

void ClientWindow::toggleConnection()
{
    if (m_client->state() == ChatClient::Disconnected) {
        const QString nick = m_nickEdit->text().trimmed();
        if (nick.isEmpty()) {
            QMessageBox::information(this, QStringLiteral("提示"),
                                     QStringLiteral("请先填写昵称再连接服务器。"));
            m_nickEdit->setFocus();
            return;
        }
        setWindowTitle(QStringLiteral("多用户聊天室 · 客户端 - %1").arg(nick));
        m_client->connectToServer(m_hostEdit->text().trimmed(),
                                  static_cast<quint16>(m_portBox->value()), nick);
    } else {
        m_client->disconnectFromServer();
    }
}

void ClientWindow::onStateChanged(int state, const QString &detail)
{
    const ChatClient::State current = static_cast<ChatClient::State>(state);

    switch (current) {
    case ChatClient::Connecting:
        m_stateLabel->setText(QStringLiteral("● 连接中"));
        m_stateLabel->setStyleSheet(QStringLiteral(
            "font-weight:600;padding:3px 10px;border-radius:10px;background:#fef3c7;color:#b45309;"));
        appendSystem(QStringLiteral("正在连接 %1:%2 …").arg(m_hostEdit->text()).arg(m_portBox->value()));
        break;
    case ChatClient::LoggingIn:
        appendSystem(QStringLiteral("已建立 TCP 连接，正在登录…"));
        break;
    case ChatClient::Online:
        m_stateLabel->setText(QStringLiteral("● 在线"));
        m_stateLabel->setStyleSheet(QStringLiteral(
            "font-weight:600;padding:3px 10px;border-radius:10px;background:#dcfce7;color:#15803d;"));
        if (!detail.isEmpty())
            appendSystem(detail, QStringLiteral("#15803d"));
        statusBar()->showMessage(QStringLiteral("已连接到 %1").arg(m_client->serverAddress()));
        break;
    case ChatClient::Disconnected:
        m_stateLabel->setText(QStringLiteral("● 未连接"));
        m_stateLabel->setStyleSheet(QStringLiteral(
            "font-weight:600;padding:3px 10px;border-radius:10px;background:#f1f5f9;color:#64748b;"));
        if (!detail.isEmpty())
            appendSystem(detail, QStringLiteral("#b91c1c"));
        statusBar()->showMessage(QStringLiteral("未连接"));
        refreshUsers(QStringList());
        clearPrivateTarget();
        break;
    }

    updateButtons();
}

void ClientWindow::updateButtons()
{
    const bool online = m_client->isOnline();
    const bool busy = (m_client->state() == ChatClient::Connecting
                       || m_client->state() == ChatClient::LoggingIn);

    m_connectButton->setText(online || busy ? QStringLiteral("断开") : QStringLiteral("连接"));
    m_sendButton->setEnabled(online);
    m_input->setEnabled(online);
    m_hostEdit->setEnabled(!online && !busy);
    m_portBox->setEnabled(!online && !busy);
    m_nickEdit->setEnabled(!online && !busy);
}

void ClientWindow::onPacket(const QJsonObject &packet)
{
    const QString type = Protocol::typeOf(packet);

    if (type == QLatin1String("chat")) {
        const QString from = packet.value(QStringLiteral("from")).toString();
        appendChat(from,
                   packet.value(QStringLiteral("text")).toString(),
                   packet.value(QStringLiteral("time")).toString(),
                   from == m_client->userName());
    } else if (type == QLatin1String("private")) {
        const QString from = packet.value(QStringLiteral("from")).toString();
        const QString to = packet.value(QStringLiteral("to")).toString();
        appendPrivate(from, to,
                      packet.value(QStringLiteral("text")).toString(),
                      packet.value(QStringLiteral("time")).toString(),
                      packet.value(QStringLiteral("self")).toBool());
    } else if (type == QLatin1String("system")) {
        appendSystem(packet.value(QStringLiteral("text")).toString());
    } else if (type == QLatin1String("users")) {
        QStringList users;
        const QJsonArray array = packet.value(QStringLiteral("users")).toArray();
        for (const QJsonValue &value : array)
            users.append(value.toString());
        refreshUsers(users);
    } else if (type == QLatin1String("error")) {
        appendSystem(QStringLiteral("服务器提示：%1").arg(packet.value(QStringLiteral("text")).toString()),
                     QStringLiteral("#b91c1c"));
    }
}

void ClientWindow::onSocketError(const QString &text)
{
    appendSystem(QStringLiteral("网络错误：%1").arg(text), QStringLiteral("#b91c1c"));
}

void ClientWindow::onUserActivated()
{
    QListWidgetItem *item = m_userList->currentItem();
    if (item == nullptr)
        return;
    choosePrivateTarget(item->text().remove(QStringLiteral("● ")));
}

void ClientWindow::sendMessage()
{
    const QString text = m_input->toPlainText().trimmed();
    if (text.isEmpty() || !m_client->isOnline())
        return;

    if (m_privateTarget.isEmpty())
        m_client->sendChat(text);
    else
        m_client->sendPrivate(m_privateTarget, text);

    m_input->clear();
}

// 统一插入一个块：显式设置块格式（对齐、段间距、底色），
// 避免沿用上一段的居中格式，导致后面的聊天内容整体变成居中。
void ClientWindow::appendBlock(const QString &html, bool centered, const QString &background)
{
    QTextCursor cursor(m_chatView->document());
    cursor.movePosition(QTextCursor::End);

    QTextBlockFormat blockFormat;
    blockFormat.setTopMargin(6);
    blockFormat.setBottomMargin(6);
    blockFormat.setAlignment(centered ? Qt::AlignHCenter : Qt::AlignLeft);
    if (!background.isEmpty()) {
        blockFormat.setBackground(QColor(background));
        blockFormat.setLeftMargin(10);
        blockFormat.setRightMargin(10);
    }

    if (!m_chatView->document()->isEmpty())
        cursor.insertBlock();
    cursor.setBlockFormat(blockFormat);
    cursor.insertHtml(html);

    m_chatView->verticalScrollBar()->setValue(m_chatView->verticalScrollBar()->maximum());
}

void ClientWindow::appendSystem(const QString &text, const QString &color)
{
    const QString html = QStringLiteral("<span style='color:%1;font-size:12px;'>—— %2 ——</span>")
                             .arg(color, text.toHtmlEscaped());
    appendBlock(html, true);
}

void ClientWindow::appendChat(const QString &from, const QString &text,
                              const QString &time, bool self)
{
    const QString nameColor = self ? QStringLiteral("#0f766e") : QStringLiteral("#2563eb");
    const QString shownName = self ? QStringLiteral("%1（我）").arg(from.toHtmlEscaped())
                                   : from.toHtmlEscaped();
    const QString html = QStringLiteral(
                             "<span style='color:#94a3b8;font-size:11px;'>[%1]</span> "
                             "<span style='color:%2;font-weight:600;'>%3</span><br/>"
                             "<span style='color:#1f2937;'>%4</span>")
                             .arg(time.toHtmlEscaped(), nameColor, shownName,
                                  text.toHtmlEscaped().replace(QStringLiteral("\n"),
                                                               QStringLiteral("<br/>")));
    appendBlock(html, false);
}

void ClientWindow::appendPrivate(const QString &from, const QString &to, const QString &text,
                                 const QString &time, bool self)
{
    const QString html = QStringLiteral(
                             "<span style='color:#94a3b8;font-size:11px;'>[%1]</span> "
                             "<span style='color:#b45309;font-weight:600;'>%2 → %3（私聊）</span><br/>"
                             "<span style='color:#1f2937;'>%4</span>")
                             .arg(time.toHtmlEscaped(),
                                  self ? QStringLiteral("%1（我）").arg(from.toHtmlEscaped())
                                       : from.toHtmlEscaped(),
                                  to.toHtmlEscaped(),
                                  text.toHtmlEscaped().replace(QStringLiteral("\n"),
                                                               QStringLiteral("<br/>")));
    appendBlock(html, false, QStringLiteral("#fff7ed"));
}

void ClientWindow::refreshUsers(const QStringList &users)
{
    m_userList->clear();
    const QString self = m_client->userName();
    for (const QString &name : users) {
        auto *item = new QListWidgetItem(name == self ? QStringLiteral("● %1（我）").arg(name)
                                                      : QStringLiteral("● %1").arg(name),
                                         m_userList);
        if (name == self)
            item->setForeground(QColor(QStringLiteral("#0f766e")));
    }
    m_userCountLabel->setText(QStringLiteral("共 %1 人").arg(users.size()));
}