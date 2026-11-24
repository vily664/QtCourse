#include "logindialog.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "common.h"
#include "databasemanager.h"

LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent)
{
    buildUi();
}

void LoginDialog::buildUi()
{
    setWindowTitle(QStringLiteral("登录 - ") + AppInfo::appTitle());
    setMinimumWidth(520);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(40, 30, 40, 20);
    root->setSpacing(10);

    QLabel *title = new QLabel(QStringLiteral("欢迎使用诊疗测试系统"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    title->setAlignment(Qt::AlignCenter);
    root->addWidget(title);

    QLabel *subTitle = new QLabel(QStringLiteral("患者信息 · 医生信息 · 科室信息 · 操作记录"), this);
    subTitle->setObjectName(QStringLiteral("pageSubTitle"));
    subTitle->setAlignment(Qt::AlignCenter);
    root->addWidget(subTitle);
    root->addSpacing(22);

    QGridLayout *form = new QGridLayout;
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(12);

    QLabel *userLabel = new QLabel(QStringLiteral("用户名："), this);
    m_userEdit = new QLineEdit(this);
    m_userEdit->setObjectName(QStringLiteral("usernameEdit"));
    m_userEdit->setPlaceholderText(QStringLiteral("例如 admin"));
    m_userEdit->setText(QStringLiteral("admin"));

    QLabel *pwdLabel = new QLabel(QStringLiteral("密　码："), this);
    m_pwdEdit = new QLineEdit(this);
    m_pwdEdit->setObjectName(QStringLiteral("passwordEdit"));
    m_pwdEdit->setPlaceholderText(QStringLiteral("请输入密码"));
    m_pwdEdit->setEchoMode(QLineEdit::Password);

    userLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    pwdLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->addWidget(userLabel, 0, 0);
    form->addWidget(m_userEdit, 0, 1);
    form->addWidget(pwdLabel, 1, 0);
    form->addWidget(m_pwdEdit, 1, 1);
    form->setColumnStretch(1, 1);
    root->addLayout(form);
    root->addSpacing(18);

    QHBoxLayout *buttons = new QHBoxLayout;
    QPushButton *registerButton = new QPushButton(QStringLiteral("注册"), this);
    registerButton->setObjectName(QStringLiteral("registerButton"));
    QPushButton *loginButton = new QPushButton(QStringLiteral("登 录"), this);
    loginButton->setObjectName(QStringLiteral("loginButton"));
    loginButton->setProperty("class", QStringLiteral("primary"));
    loginButton->setStyleSheet(QStringLiteral("QPushButton { background:#2F6FED; color:#FFFFFF; "
                                              "border:1px solid #2F6FED; font-weight:600; padding:6px 28px; }"));
    loginButton->setDefault(true);

    buttons->addWidget(registerButton);
    buttons->addStretch();
    buttons->addWidget(loginButton);
    root->addLayout(buttons);
    root->addStretch();

    QLabel *devLabel = new QLabel(
        QStringLiteral("开发者：%1　学号：%2　班级：%3")
            .arg(AppInfo::developerName(), AppInfo::developerId(), AppInfo::developerClass()),
        this);
    devLabel->setObjectName(QStringLiteral("hintLabel"));
    devLabel->setAlignment(Qt::AlignCenter);
    root->addWidget(devLabel);

    QLabel *versionLabel = new QLabel(
        QStringLiteral("Qt 版本：%1　数据库：SQLite").arg(QString::fromLatin1(qVersion())), this);
    versionLabel->setObjectName(QStringLiteral("hintLabel"));
    versionLabel->setAlignment(Qt::AlignCenter);
    root->addWidget(versionLabel);

    connect(loginButton, &QPushButton::clicked, this, &LoginDialog::submitLogin);
    connect(registerButton, &QPushButton::clicked, this, &LoginDialog::submitRegister);
    connect(m_pwdEdit, &QLineEdit::returnPressed, this, &LoginDialog::submitLogin);
}

void LoginDialog::submitLogin()
{
    const QString user = m_userEdit->text().trimmed();
    const QString password = m_pwdEdit->text();

    if (user.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请输入用户名。"));
        m_userEdit->setFocus();
        return;
    }
    if (password.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请输入密码。"));
        m_pwdEdit->setFocus();
        return;
    }

    int userId = 0;
    QString fullName;
    QString error;
    if (!DatabaseManager::instance().authenticate(user, password, &userId, &fullName, &error)) {
        QMessageBox::warning(this, QStringLiteral("登录失败"), error);
        m_pwdEdit->clear();
        m_pwdEdit->setFocus();
        return;
    }

    m_userId = userId;
    m_fullName = fullName;
    m_userName = user;
    DatabaseManager::instance().logOperation(userId,
        QStringLiteral("登录系统（账号：%1）").arg(user));
    accept();
}

void LoginDialog::submitRegister()
{
    const QString user = m_userEdit->text().trimmed();
    const QString password = m_pwdEdit->text();
    if (user.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("注册提示"),
                             QStringLiteral("请先在上方填写要注册的用户名和密码。"));
        return;
    }

    bool ok = false;
    const QString fullName = QInputDialog::getText(
        this, QStringLiteral("注册新用户"), QStringLiteral("请输入真实姓名："),
        QLineEdit::Normal, QString(), &ok);
    if (!ok)
        return;

    QString error;
    if (!DatabaseManager::instance().registerUser(user, password, fullName, &error)) {
        QMessageBox::warning(this, QStringLiteral("注册失败"), error);
        return;
    }
    QMessageBox::information(this, QStringLiteral("注册成功"),
                             QStringLiteral("账号“%1”注册成功，请使用该账号登录。").arg(user));
}
