#include "patientmodel.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlRecord>

#include "databasemanager.h"

PatientModel::PatientModel(QObject *parent)
    : QSqlTableModel(parent, DatabaseManager::instance().database())
{
    setTable(QStringLiteral("Patient"));
    setEditStrategy(QSqlTableModel::OnManualSubmit);
    setSort(IdColumn, Qt::AscendingOrder);

    setHeaderData(IdColumn,      Qt::Horizontal, QStringLiteral("ID"));
    setHeaderData(IdCardColumn,  Qt::Horizontal, QStringLiteral("身份证号"));
    setHeaderData(NameColumn,    Qt::Horizontal, QStringLiteral("姓名"));
    setHeaderData(SexColumn,     Qt::Horizontal, QStringLiteral("性别"));
    setHeaderData(DobColumn,     Qt::Horizontal, QStringLiteral("出生日期"));
    setHeaderData(HeightColumn,  Qt::Horizontal, QStringLiteral("身高(cm)"));
    setHeaderData(WeightColumn,  Qt::Horizontal, QStringLiteral("体重(kg)"));
    setHeaderData(MobileColumn,  Qt::Horizontal, QStringLiteral("手机号"));
    setHeaderData(AgeColumn,     Qt::Horizontal, QStringLiteral("年龄"));
    setHeaderData(CreatedColumn, Qt::Horizontal, QStringLiteral("建档时间"));

    select();
}

void PatientModel::refresh()
{
    select();
}

bool PatientModel::addPatient(const Patient &patient, QString *error)
{
    QSqlRecord rec = record();
    rec.setValue(QStringLiteral("ID_CARD"), patient.idCard.trimmed());
    rec.setValue(QStringLiteral("NAME"), patient.name.trimmed());
    rec.setValue(QStringLiteral("SEX"), patient.sex);
    rec.setValue(QStringLiteral("DOB"), patient.dob);
    rec.setValue(QStringLiteral("HEIGHT"), patient.height);
    rec.setValue(QStringLiteral("WEIGHT"), patient.weight);
    rec.setValue(QStringLiteral("MOBILEPHONE"), patient.mobile.trimmed());
    rec.setValue(QStringLiteral("AGE"), patient.age);
    rec.setValue(QStringLiteral("CREATEDTIMESTAMP"),
                 QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));

    if (!insertRecord(-1, rec)) {
        if (error)
            *error = friendlySqlError(lastError().text());
        refresh();
        return false;
    }
    if (!submitAll()) {
        const QString message = friendlySqlError(lastError().text());
        revertAll();
        refresh();
        if (error)
            *error = message;
        return false;
    }
    refresh();
    return true;
}

bool PatientModel::updatePatient(const Patient &patient, QString *error)
{
    const int row = rowOfId(patient.id);
    if (row < 0) {
        if (error)
            *error = QStringLiteral("未找到 ID 为 %1 的患者记录，可能已被删除。").arg(patient.id);
        refresh();
        return false;
    }

    QSqlRecord rec = record(row);
    rec.setValue(QStringLiteral("ID_CARD"), patient.idCard.trimmed());
    rec.setValue(QStringLiteral("NAME"), patient.name.trimmed());
    rec.setValue(QStringLiteral("SEX"), patient.sex);
    rec.setValue(QStringLiteral("DOB"), patient.dob);
    rec.setValue(QStringLiteral("HEIGHT"), patient.height);
    rec.setValue(QStringLiteral("WEIGHT"), patient.weight);
    rec.setValue(QStringLiteral("MOBILEPHONE"), patient.mobile.trimmed());
    rec.setValue(QStringLiteral("AGE"), patient.age);
    setRecord(row, rec);

    if (!submitAll()) {
        const QString message = friendlySqlError(lastError().text());
        revertAll();
        refresh();
        if (error)
            *error = message;
        return false;
    }
    refresh();
    return true;
}

bool PatientModel::deletePatient(int patientId, QString *error)
{
    const int row = rowOfId(patientId);
    if (row < 0) {
        if (error)
            *error = QStringLiteral("未找到 ID 为 %1 的患者记录，可能已被删除。").arg(patientId);
        refresh();
        return false;
    }

    if (!removeRow(row)) {
        if (error)
            *error = friendlySqlError(lastError().text());
        refresh();
        return false;
    }
    if (!submitAll()) {
        const QString message = friendlySqlError(lastError().text());
        revertAll();
        refresh();
        if (error)
            *error = message;
        return false;
    }
    refresh();
    return true;
}

int PatientModel::rowOfId(int patientId) const
{
    for (int row = 0; row < rowCount(); ++row) {
        if (data(index(row, IdColumn), Qt::DisplayRole).toInt() == patientId)
            return row;
    }
    return -1;
}

QString PatientModel::friendlySqlError(const QString &rawError)
{
    const QString text = rawError.trimmed();
    if (text.isEmpty())
        return QStringLiteral("数据库操作失败，未获取到错误信息。");
    if (text.contains(QStringLiteral("UNIQUE constraint failed: Patient.ID_CARD")))
        return QStringLiteral("该身份证号已存在，不能重复录入。");
    if (text.contains(QStringLiteral("NOT NULL constraint failed: Patient.ID_CARD")))
        return QStringLiteral("身份证号不能为空。");
    if (text.contains(QStringLiteral("NOT NULL constraint failed: Patient.NAME")))
        return QStringLiteral("姓名不能为空。");
    if (text.contains(QStringLiteral("database is locked")))
        return QStringLiteral("数据库被其他程序占用（如 Navicat），请关闭后重试。");
    return QStringLiteral("数据库操作失败：%1").arg(text);
}

QVariant PatientModel::data(const QModelIndex &index, int role) const
{
    if (role == Qt::TextAlignmentRole) {
        switch (index.column()) {
        case IdColumn:
        case SexColumn:
        case DobColumn:
        case HeightColumn:
        case WeightColumn:
        case AgeColumn:
        case CreatedColumn:
            return QVariant(int(Qt::AlignCenter));
        default:
            break;
        }
    }
    return QSqlTableModel::data(index, role);
}
