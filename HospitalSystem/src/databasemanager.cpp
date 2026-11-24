#include "databasemanager.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
const char *kConnectionName = "hospital_connection";

// 建表语句：字段长度按“请将字段调整至合适的大小”的要求设置
const char *kCreateTables[] = {
    "CREATE TABLE IF NOT EXISTS Department ("
    "  ID INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  NAME VARCHAR(30) NOT NULL UNIQUE"
    ")",

    "CREATE TABLE IF NOT EXISTS Doctor ("
    "  ID INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  EMPLOYEE_NO VARCHAR(20) NOT NULL UNIQUE,"
    "  NAME VARCHAR(20) NOT NULL,"
    "  DEPARTMENT_ID INTEGER,"
    "  FOREIGN KEY (DEPARTMENT_ID) REFERENCES Department(ID)"
    ")",

    "CREATE TABLE IF NOT EXISTS Patient ("
    "  ID INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  ID_CARD VARCHAR(18) NOT NULL UNIQUE,"
    "  NAME VARCHAR(20) NOT NULL,"
    "  SEX VARCHAR(2) NOT NULL DEFAULT '男',"
    "  DOB DATE,"
    "  HEIGHT REAL DEFAULT 0,"
    "  WEIGHT REAL DEFAULT 0,"
    "  MOBILEPHONE VARCHAR(11),"
    "  AGE INTEGER,"
    "  CREATEDTIMESTAMP DATETIME DEFAULT (datetime('now', 'localtime'))"
    ")",

    "CREATE TABLE IF NOT EXISTS User ("
    "  ID INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  FULLNAME VARCHAR(20) NOT NULL,"
    "  USERNAME VARCHAR(20) NOT NULL UNIQUE,"
    "  PASSWORD VARCHAR(32) NOT NULL"
    ")",

    "CREATE TABLE IF NOT EXISTS History ("
    "  ID INTEGER PRIMARY KEY AUTOINCREMENT,"
    "  USER_ID INTEGER,"
    "  EVENT VARCHAR(100) NOT NULL,"
    "  TIMESTAMP DATETIME DEFAULT (datetime('now', 'localtime')),"
    "  FOREIGN KEY (USER_ID) REFERENCES User(ID)"
    ")"
};

int calcAge(const QString &dob)
{
    QDate birth = QDate::fromString(dob, QStringLiteral("yyyy-MM-dd"));
    if (!birth.isValid())
        return 0;
    QDate today = QDate::currentDate();
    int age = today.year() - birth.year();
    if (today.month() < birth.month()
        || (today.month() == birth.month() && today.day() < birth.day()))
        --age;
    return age < 0 ? 0 : age;
}
} // namespace

DatabaseManager &DatabaseManager::instance()
{
    static DatabaseManager manager;
    return manager;
}

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent)
{
}

DatabaseManager::~DatabaseManager()
{
    close();
}

bool DatabaseManager::open(const QString &dbPath)
{
    close();
    m_lastError.clear();
    m_dbPath = dbPath;

    QFileInfo info(dbPath);
    QDir dir = info.absoluteDir();
    if (!dir.exists() && !QDir().mkpath(dir.absolutePath())) {
        setError(QStringLiteral("无法创建数据库目录：%1").arg(dir.absolutePath()));
        return false;
    }

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                     QString::fromLatin1(kConnectionName));
    m_db.setDatabaseName(dbPath);
    if (!m_db.open()) {
        setError(m_db.lastError().text().trimmed());
        return false;
    }

    QSqlQuery pragma(m_db);
    pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"));

    if (!createTables())
        return false;
    if (!prepareDemoData())
        return false;
    return true;
}

void DatabaseManager::close()
{
    if (m_db.isOpen())
        m_db.close();
    m_db = QSqlDatabase();
    if (QSqlDatabase::contains(QString::fromLatin1(kConnectionName)))
        QSqlDatabase::removeDatabase(QString::fromLatin1(kConnectionName));
    m_lastError.clear();
}

bool DatabaseManager::isOpen() const
{
    return m_db.isValid() && m_db.isOpen();
}

QSqlDatabase DatabaseManager::database() const
{
    return m_db;
}

bool DatabaseManager::createTables()
{
    for (const char *sql : kCreateTables) {
        QSqlQuery query(m_db);
        if (!query.exec(QString::fromUtf8(sql))) {
            setError(QStringLiteral("建表失败：%1").arg(query.lastError().text().trimmed()));
            return false;
        }
    }
    return true;
}

bool DatabaseManager::prepareDemoData()
{
    QSqlQuery query(m_db);

    // 科室
    query.exec(QStringLiteral("SELECT COUNT(*) FROM Department"));
    if (query.next() && query.value(0).toInt() == 0) {
        const QStringList departments = {
            QStringLiteral("内科"), QStringLiteral("外科"), QStringLiteral("儿科"),
            QStringLiteral("骨科"), QStringLiteral("影像科")
        };
        for (const QString &name : departments) {
            QSqlQuery insert(m_db);
            insert.prepare(QStringLiteral("INSERT INTO Department (NAME) VALUES (?)"));
            insert.addBindValue(name);
            insert.exec();
        }
    }

    // 医生
    query.exec(QStringLiteral("SELECT COUNT(*) FROM Doctor"));
    if (query.next() && query.value(0).toInt() == 0) {
        struct DoctorSeed { const char *no; const char *name; const char *dept; };
        const DoctorSeed seeds[] = {
            {"D001", "王建国", "内科"},
            {"D002", "李慧敏", "外科"},
            {"D003", "张晓东", "儿科"},
            {"D004", "陈志强", "骨科"},
            {"D005", "周敏", "影像科"}
        };
        for (const DoctorSeed &d : seeds) {
            QSqlQuery insert(m_db);
            insert.prepare(QStringLiteral(
                "INSERT INTO Doctor (EMPLOYEE_NO, NAME, DEPARTMENT_ID) "
                "VALUES (?, ?, (SELECT ID FROM Department WHERE NAME = ?))"));
            insert.addBindValue(QString::fromUtf8(d.no));
            insert.addBindValue(QString::fromUtf8(d.name));
            insert.addBindValue(QString::fromUtf8(d.dept));
            insert.exec();
        }
    }

    // 患者（演示数据，方便直接看到表格效果）
    query.exec(QStringLiteral("SELECT COUNT(*) FROM Patient"));
    if (query.next() && query.value(0).toInt() == 0) {
        struct PatientSeed {
            const char *idCard; const char *name; const char *sex; const char *dob;
            double height; double weight; const char *mobile; const char *created;
        };
        const PatientSeed seeds[] = {
            {"440301199003121234", "张伟",   "男", "1990-03-12", 172.0, 68.5, "13800138001", "2026-11-20 09:12:31"},
            {"440301199508245621", "李娜",   "女", "1995-08-24", 162.0, 52.0, "13900139002", "2026-11-20 09:31:07"},
            {"441900201203157712", "王小明", "男", "2012-03-15", 128.0, 26.0, "13700137003", "2026-11-21 10:05:45"},
            {"440301198711052219", "陈静",   "女", "1987-11-05", 158.0, 55.5, "13600136004", "2026-11-21 14:22:18"},
            {"441900196406010017", "赵国强", "男", "1964-06-01", 175.0, 74.0, "13500135005", "2026-11-21 15:40:02"},
            {"440301200104235666", "刘芳",   "女", "2001-04-23", 165.0, 50.0, "13400134006", "2026-11-22 08:55:33"},
            {"441900197809306688", "黄志明", "男", "1978-09-30", 170.0, 66.0, "13300133007", "2026-11-22 11:18:49"},
            {"440301199909142233", "吴艳",   "女", "1999-09-14", 160.0, 48.5, "13200132008", "2026-11-22 16:03:21"}
        };
        for (const PatientSeed &p : seeds) {
            QSqlQuery insert(m_db);
            insert.prepare(QStringLiteral(
                "INSERT INTO Patient (ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, CREATEDTIMESTAMP) "
                "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)"));
            insert.addBindValue(QString::fromUtf8(p.idCard));
            insert.addBindValue(QString::fromUtf8(p.name));
            insert.addBindValue(QString::fromUtf8(p.sex));
            insert.addBindValue(QString::fromUtf8(p.dob));
            insert.addBindValue(p.height);
            insert.addBindValue(p.weight);
            insert.addBindValue(QString::fromUtf8(p.mobile));
            insert.addBindValue(calcAge(QString::fromUtf8(p.dob)));
            insert.addBindValue(QString::fromUtf8(p.created));
            insert.exec();
        }
    }

    // 登录账号
    query.exec(QStringLiteral("SELECT COUNT(*) FROM User"));
    if (query.next() && query.value(0).toInt() == 0) {
        struct UserSeed { const char *fullName; const char *userName; const char *password; };
        const UserSeed seeds[] = {
            {"管理员", "admin", "123456"},
            {"陈嘉茹", "chenjiaru", "123456"}
        };
        for (const UserSeed &u : seeds) {
            QSqlQuery insert(m_db);
            insert.prepare(QStringLiteral(
                "INSERT INTO User (FULLNAME, USERNAME, PASSWORD) VALUES (?, ?, ?)"));
            insert.addBindValue(QString::fromUtf8(u.fullName));
            insert.addBindValue(QString::fromUtf8(u.userName));
            insert.addBindValue(QString::fromUtf8(u.password));
            insert.exec();
        }
    }

    return true;
}

bool DatabaseManager::authenticate(const QString &username, const QString &password,
                                   int *userId, QString *fullName, QString *error)
{
    if (!isOpen()) {
        if (error)
            *error = QStringLiteral("数据库尚未连接。");
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "SELECT ID, FULLNAME, PASSWORD FROM User WHERE USERNAME = ?"));
    query.addBindValue(username);
    if (!query.exec()) {
        if (error)
            *error = QStringLiteral("查询用户失败：%1").arg(query.lastError().text().trimmed());
        return false;
    }
    if (!query.next()) {
        if (error)
            *error = QStringLiteral("用户“%1”不存在，请检查用户名或先注册。").arg(username);
        return false;
    }
    const QString stored = query.value(2).toString();
    if (stored != password) {
        if (error)
            *error = QStringLiteral("密码错误，请重新输入。");
        return false;
    }
    if (userId)
        *userId = query.value(0).toInt();
    if (fullName)
        *fullName = query.value(1).toString();
    return true;
}

bool DatabaseManager::registerUser(const QString &username, const QString &password,
                                   const QString &fullName, QString *error)
{
    if (!isOpen()) {
        if (error)
            *error = QStringLiteral("数据库尚未连接。");
        return false;
    }
    if (username.trimmed().isEmpty() || password.trimmed().isEmpty()) {
        if (error)
            *error = QStringLiteral("用户名和密码不能为空。");
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "INSERT INTO User (FULLNAME, USERNAME, PASSWORD) VALUES (?, ?, ?)"));
    query.addBindValue(fullName.trimmed().isEmpty() ? username.trimmed() : fullName.trimmed());
    query.addBindValue(username.trimmed());
    query.addBindValue(password);
    if (!query.exec()) {
        if (error) {
            QString text = query.lastError().text().trimmed();
            if (text.contains(QStringLiteral("UNIQUE"), Qt::CaseInsensitive))
                *error = QStringLiteral("用户名“%1”已被注册，请更换。").arg(username.trimmed());
            else
                *error = QStringLiteral("注册失败：%1").arg(text);
        }
        return false;
    }
    return true;
}

bool DatabaseManager::logOperation(int userId, const QString &event)
{
    if (!isOpen())
        return false;

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "INSERT INTO History (USER_ID, EVENT, TIMESTAMP) VALUES (?, ?, ?)"));
    query.addBindValue(userId);
    query.addBindValue(event.left(100));
    query.addBindValue(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
    if (!query.exec()) {
        m_lastError = query.lastError().text().trimmed();
        return false;
    }
    return true;
}
