#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <QByteArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

/*!
 * \brief 应用层协议：一行一个紧凑 JSON，以 '\n' 分隔。
 *
 * 客户端 -> 服务器： login / chat / private / list / logout
 * 服务器 -> 客户端： login_ok / login_fail / users / chat / private / system / error
 *
 * 之所以自定义文本协议而不用 QDataStream 传结构体，是为了便于抓包阅读与日志排查，
 * 并且服务器与客户端共用同一套编解码函数，避免两端口径不一致。
 */
namespace Protocol {

const quint16 kDefaultPort = 8888;
const int kMaxLineBytes = 64 * 1024;   // 单条报文上限，超长直接丢弃，防止缓冲区被撑大

// 编码：对象 -> 一行 JSON（含结尾换行）
QByteArray encode(const QJsonObject &object);

// 解码：一行 JSON -> 对象，失败返回 false
bool decode(const QByteArray &line, QJsonObject *object);

QString nowTime();                       // HH:mm:ss
QString typeOf(const QJsonObject &object);

// ---- 客户端请求 ----
QJsonObject makeLogin(const QString &name);
QJsonObject makeChat(const QString &text);
QJsonObject makePrivate(const QString &to, const QString &text);
QJsonObject makeList();
QJsonObject makeLogout();

// ---- 服务器应答 ----
QJsonObject makeLoginOk(const QString &name);
QJsonObject makeLoginFail(const QString &reason);
QJsonObject makeUsers(const QStringList &users);
QJsonObject makeChatEcho(const QString &from, const QString &text, const QString &time);
QJsonObject makePrivateEcho(const QString &from, const QString &to, const QString &text,
                            const QString &time, bool fromSelf);
QJsonObject makeSystem(const QString &text, const QString &time);
QJsonObject makeError(const QString &text);

bool isClientRequest(const QJsonObject &object);

} // namespace Protocol

#endif // PROTOCOL_H