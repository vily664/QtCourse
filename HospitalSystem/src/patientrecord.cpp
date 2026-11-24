#include "patientrecord.h"

#include <QDate>
#include <QRegularExpression>

QString PatientValidator::validate(const Patient &patient)
{
    const QString name = patient.name.trimmed();
    if (name.isEmpty())
        return QStringLiteral("姓名不能为空。");
    if (name.length() > 20)
        return QStringLiteral("姓名长度不能超过 20 个字符。");

    const QString idCard = patient.idCard.trimmed();
    if (idCard.isEmpty())
        return QStringLiteral("身份证号不能为空。");
    QRegularExpression idPattern(QStringLiteral("^([0-9]{17}[0-9Xx]|[0-9]{15})$"));
    if (!idPattern.match(idCard).hasMatch())
        return QStringLiteral("身份证号格式不正确，应为 18 位（末位可为 X）或 15 位。");

    if (patient.sex != QStringLiteral("男") && patient.sex != QStringLiteral("女"))
        return QStringLiteral("性别只能选择“男”或“女”。");

    const QDate dob = QDate::fromString(patient.dob, QStringLiteral("yyyy-MM-dd"));
    if (!dob.isValid())
        return QStringLiteral("出生日期格式不正确，应为 yyyy-MM-dd。");
    if (dob > QDate::currentDate())
        return QStringLiteral("出生日期不能晚于当前日期。");

    if (patient.height < 30.0 || patient.height > 250.0)
        return QStringLiteral("身高应在 30 ~ 250 cm 之间。");
    if (patient.weight < 1.0 || patient.weight > 300.0)
        return QStringLiteral("体重应在 1 ~ 300 kg 之间。");

    const QString mobile = patient.mobile.trimmed();
    if (mobile.isEmpty())
        return QStringLiteral("手机号不能为空。");
    QRegularExpression mobilePattern(QStringLiteral("^1[3-9][0-9]{9}$"));
    if (!mobilePattern.match(mobile).hasMatch())
        return QStringLiteral("手机号格式不正确，应为 11 位数字且以 1 开头。");

    return QString();
}

int PatientValidator::ageFromDob(const QString &dob, bool *ok)
{
    const QDate birth = QDate::fromString(dob, QStringLiteral("yyyy-MM-dd"));
    if (!birth.isValid() || birth > QDate::currentDate()) {
        if (ok)
            *ok = false;
        return 0;
    }
    const QDate today = QDate::currentDate();
    int age = today.year() - birth.year();
    if (today.month() < birth.month()
        || (today.month() == birth.month() && today.day() < birth.day()))
        --age;
    if (age < 0)
        age = 0;
    if (ok)
        *ok = true;
    return age;
}
