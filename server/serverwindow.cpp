#include "serverwindow.h"

#include "chatserver.h"
#include "protocol.h"

#include <QDateTime>
#include <QFont>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollBar>
#include <QSpinBox>
#include <QSplitter>
#include <QStatusBar>
#include <QVBoxLayout>

ServerWindow::ServerWindow(QWidget *parent)
    : QMainWindow(parent)
{
    m_server = new ChatServer(this);
    buildUi();
    applyStyle();

    connect(m_server, &ChatServer::logLine, this, &ServerWindow::appendLog);
    connect(m_server, &ChatServer::usersChanged, this, &ServerWindow::refreshUsers);
    connect(m_server, &ChatServer::statusChanged, this, &ServerWindow::onStatusChanged);
    connect(m_server, &ChatServer::statisticsChanged, this, &ServerWindow::refreshStatistics);

    onStatusChanged(false, Protocol::kDefaultPort);
    refreshStatistics();
    refreshUsers(QStringList());
}

ServerWindow::~ServerWindow() = default;

void ServerWindow::buildUi()
{
    setWindowTitle(QStringLiteral("多用户聊天室 · 服务器端"));
    resize(1000, 640);

    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(14, 12, 14, 10);
    root->setSpacing(10);

    // ---- 顶部控制条 ----
    auto *controlBox = new QGroupBox(QStringLiteral("服务控制"), central);
    auto *controlLayout = new QHBoxLayout(controlBox);
    controlLayout->setContentsMargins(12, 8, 12, 10);
    controlLayout->setSpacing(10);

    m_statusLabel = new QLabel(controlBox);
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));
    // 状态标签按字体实际宽度留空间，避免监听地址被截断
    m_statusLabel->setMinimumWidth(
        m_statusLabel->fontMetrics().horizontalAdvance(
            QStringLiteral("正在监听 255.255.255.255:65535")) + 28);
    m_statusLabel->setAlignment(Qt::AlignCenter);

    controlLayout->addWidget(new QLabel(QStringLiteral("监听端口"), controlBox));
    m_portBox = new QSpinBox(controlBox);
    m_portBox->setRange(1024, 65535);
    m_portBox->setValue(Protocol::kDefaultPort);
    m_portBox->setFixedWidth(110);
    controlLayout->addWidget(m_portBox);

    m_toggleButton = new QPushButton(QStringLiteral("启动服务器"), controlBox);
    m_toggleButton->setObjectName(QStringLiteral("primaryButton"));
    m_toggleButton->setMinimumWidth(120);
    controlLayout->addWidget(m_toggleButton);

    controlLayout->addSpacing(12);
    m_statLabel = new QLabel(controlBox);
    controlLayout->addWidget(m_statLabel, 1);

    root->addWidget(controlBox);

    // ---- 中部：用户列表 + 日志 ----
    auto *splitter = new QSplitter(Qt::Horizontal, central);
    splitter->setChildrenCollapsible(false);

    auto *userBox = new QGroupBox(QStringLiteral("在线用户"), splitter);
    auto *userLayout = new QVBoxLayout(userBox);
    userLayout->setContentsMargins(10, 8, 10, 10);
    m_userCountLabel = new QLabel(userBox);
    m_userCountLabel->setObjectName(QStringLiteral("hintLabel"));
    m_userList = new QListWidget(userBox);
    m_userList->setAlternatingRowColors(true);
    userLayout->addWidget(m_userCountLabel);
    userLayout->addWidget(m_userList, 1);

    auto *logBox = new QGroupBox(QStringLiteral("服务器运行日志（含工作线程编号）"), splitter);
    auto *logLayout = new QVBoxLayout(logBox);
    logLayout->setContentsMargins(10, 8, 10, 10);
    m_logView = new QPlainTextEdit(logBox);
    m_logView->setReadOnly(true);
    m_logView->setMaximumBlockCount(3000);
    m_logView->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    QFont mono(QStringLiteral("Consolas"), 9);
    mono.setStyleHint(QFont::Monospace);
    m_logView->setFont(mono);
    logLayout->addWidget(m_logView);

    splitter->addWidget(userBox);
    splitter->addWidget(logBox);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    splitter->setSizes(QList<int>() << 220 << 640);

    root->addWidget(splitter, 1);
    setCentralWidget(central);

    statusBar()->showMessage(QStringLiteral("就绪"));
    connect(m_toggleButton, &QPushButton::clicked, this, &ServerWindow::toggleServer);
}

void ServerWindow::applyStyle()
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
        "QListWidget { background: #ffffff; border: 1px solid #e1e7f0; border-radius: 6px; }"
        "QListWidget::item { padding: 7px 8px; }"
        "QListWidget::item:selected { background: #e2ecff; color: #1e3a8a; }"
        "QPlainTextEdit { background: #0f172a; color: #d7e3f4; border: 1px solid #0b1220;"
        "                 border-radius: 6px; selection-background-color: #2563eb; }"
        "QSpinBox { background: white; border: 1px solid #cbd5e1; border-radius: 6px; padding: 4px 6px; }"
        "QLabel#statusLabel { font-weight: 600; padding: 3px 10px; border-radius: 10px;"
        "                     background: #fde2e1; color: #b91c1c; }"
        "QLabel#hintLabel { color: #64748b; }"
        "QStatusBar { color: #475569; }"));
}

void ServerWindow::startListening(quint16 port)
{
    QString error;
    if (!m_server->start(port, &error)) {
        appendLog(QStringLiteral("启动失败：%1").arg(error));
        QMessageBox::warning(this, QStringLiteral("启动失败"),
                             QStringLiteral("无法在端口 %1 上监听：\n%2").arg(port).arg(error));
        return;
    }
    m_portBox->setValue(port);
    statusBar()->showMessage(QStringLiteral("服务器正在运行"));
}

void ServerWindow::stopListening()
{
    m_server->stop();
    statusBar()->showMessage(QStringLiteral("服务器已停止"));
}

void ServerWindow::toggleServer()
{
    if (m_server->isListening())
        stopListening();
    else
        startListening(static_cast<quint16>(m_portBox->value()));
}

void ServerWindow::appendLog(const QString &line)
{
    m_logView->appendPlainText(line);
    m_logView->verticalScrollBar()->setValue(m_logView->verticalScrollBar()->maximum());
}

void ServerWindow::refreshUsers(const QStringList &users)
{
    m_userList->clear();
    for (const QString &name : users)
        m_userList->addItem(name);
    m_userCountLabel->setText(QStringLiteral("共 %1 人").arg(users.size()));
}

void ServerWindow::onStatusChanged(bool listening, quint16 port)
{
    if (listening) {
        m_statusLabel->setText(QStringLiteral("● 正在监听 0.0.0.0:%1").arg(port));
        m_statusLabel->setStyleSheet(QStringLiteral(
            "font-weight:600;padding:3px 10px;border-radius:10px;background:#dcfce7;color:#15803d;"));
        m_toggleButton->setText(QStringLiteral("停止服务器"));
        m_portBox->setEnabled(false);
        setWindowTitle(QStringLiteral("多用户聊天室 · 服务器端（监听 %1）").arg(port));
    } else {
        m_statusLabel->setText(QStringLiteral("● 服务未启动"));
        m_statusLabel->setStyleSheet(QStringLiteral(
            "font-weight:600;padding:3px 10px;border-radius:10px;background:#fde2e1;color:#b91c1c;"));
        m_toggleButton->setText(QStringLiteral("启动服务器"));
        m_portBox->setEnabled(true);
        setWindowTitle(QStringLiteral("多用户聊天室 · 服务器端"));
    }
}

void ServerWindow::refreshStatistics()
{
    m_statLabel->setText(QStringLiteral("当前连接 %1 · 峰值 %2 · 线程池 %3 线程")
                             .arg(m_server->connectionCount())
                             .arg(m_server->peakConnections())
                             .arg(m_server->poolMaxThreads()));
}