#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QString>

// 数据库访问的唯一入口（单例 + 命名连接）。
// 负责：连接 SQLite、建表、初始化演示数据、登录校验、写操作日志。
class DatabaseManager : public QObject
{
    Q_OBJECT
public:
    static DatabaseManager &instance();

    bool open(const QString &dbPath);
    void close();

    bool isOpen() const;
    QSqlDatabase database() const;
    QString dbPath() const { return m_dbPath; }
    QString lastError() const { return m_lastError; }

    // 登录校验：区分“用户不存在”和“密码错误”两种情况
    bool authenticate(const QString &username, const QString &password,
                      int *userId, QString *fullName, QString *error);

    // 注册新用户（实验选做的“注册”按钮）
    bool registerUser(const QString &username, const QString &password,
                      const QString &fullName, QString *error);

    // 写入操作日志（History 表）
    bool logOperation(int userId, const QString &event);

private:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager() override;

    bool createTables();
    bool prepareDemoData();
    void setError(const QString &text) { m_lastError = text; }

    QString m_dbPath;
    QString m_lastError;
    QSqlDatabase m_db;
};

#endif // DATABASEMANAGER_H
