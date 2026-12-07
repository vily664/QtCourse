#include "protocol.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>

namespace Protocol {

QByteArray encode(const QJsonObject &object)
{
    QByteArray line = QJsonDocument(object).toJson(QJsonDocument::Compact);
    line.append('\n');
    return line;
}

bool decode(const QByteArray &line, QJsonObject *object)
{
    if (line.isEmpty() || object == nullptr)
        return false;

    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(line, &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject())
        return false;

    *object = doc.object();
    return true;
}

QString nowTime()
{
    return QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
}

QString typeOf(const QJsonObject &object)
{
    return object.value(QStringLiteral("type")).toString();
}

QJsonObject makeLogin(const QString &name)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("login"));
    object.insert(QStringLiteral("name"), name);
    return object;
}

QJsonObject makeChat(const QString &text)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("chat"));
    object.insert(QStringLiteral("text"), text);
    return object;
}

QJsonObject makePrivate(const QString &to, const QString &text)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("private"));
    object.insert(QStringLiteral("to"), to);
    object.insert(QStringLiteral("text"), text);
    return object;
}

QJsonObject makeList()
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("list"));
    return object;
}

QJsonObject makeLogout()
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("logout"));
    return object;
}

QJsonObject makeLoginOk(const QString &name)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("login_ok"));
    object.insert(QStringLiteral("name"), name);
    return object;
}

QJsonObject makeLoginFail(const QString &reason)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("login_fail"));
    object.insert(QStringLiteral("reason"), reason);
    return object;
}

QJsonObject makeUsers(const QStringList &users)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("users"));
    object.insert(QStringLiteral("users"), QJsonArray::fromStringList(users));
    return object;
}

QJsonObject makeChatEcho(const QString &from, const QString &text, const QString &time)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("chat"));
    object.insert(QStringLiteral("from"), from);
    object.insert(QStringLiteral("text"), text);
    object.insert(QStringLiteral("time"), time);
    return object;
}

QJsonObject makePrivateEcho(const QString &from, const QString &to, const QString &text,
                            const QString &time, bool fromSelf)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("private"));
    object.insert(QStringLiteral("from"), from);
    object.insert(QStringLiteral("to"), to);
    object.insert(QStringLiteral("text"), text);
    object.insert(QStringLiteral("time"), time);
    object.insert(QStringLiteral("self"), fromSelf);
    return object;
}

QJsonObject makeSystem(const QString &text, const QString &time)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("system"));
    object.insert(QStringLiteral("text"), text);
    object.insert(QStringLiteral("time"), time);
    return object;
}

QJsonObject makeError(const QString &text)
{
    QJsonObject object;
    object.insert(QStringLiteral("type"), QStringLiteral("error"));
    object.insert(QStringLiteral("text"), text);
    return object;
}

bool isClientRequest(const QJsonObject &object)
{
    const QString type = typeOf(object);
    return type == QLatin1String("login") || type == QLatin1String("chat")
            || type == QLatin1String("private") || type == QLatin1String("list")
            || type == QLatin1String("logout");
}

} // namespace Protocol