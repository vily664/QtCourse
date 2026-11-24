#ifndef PATIENTRECORD_H
#define PATIENTRECORD_H

#include <QString>

// 患者记录（与 Patient 表一一对应，界面与模型之间传递该结构体）
struct Patient
{
    int     id = 0;
    QString idCard;
    QString name;
    QString sex;
    QString dob;
    double  height = 0.0;
    double  weight = 0.0;
    QString mobile;
    int     age = 0;
};

// 新增/修改前的字段校验，返回空字符串表示校验通过
namespace PatientValidator {
QString validate(const Patient &patient);
int ageFromDob(const QString &dob, bool *ok = nullptr);
}

#endif // PATIENTRECORD_H
