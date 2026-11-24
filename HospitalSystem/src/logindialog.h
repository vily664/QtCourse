#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>

class QLineEdit;

// 登录窗口：校验用户名/密码，区分“用户不存在”与“密码错误”，
// 并在界面上显示开发者学号与姓名（实验要求）。
class LoginDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LoginDialog(QWidget *parent = nullptr);

    int userId() const { return m_userId; }
    QString fullName() const { return m_fullName; }
    QString userName() const { return m_userName; }

public slots:
    void submitLogin();
    void submitRegister();

private:
    void buildUi();

    QLineEdit *m_userEdit = nullptr;
    QLineEdit *m_pwdEdit = nullptr;
    int m_userId = 0;
    QString m_fullName;
    QString m_userName;
};

#endif // LOGINDIALOG_H
