#ifndef PATIENTMODEL_H
#define PATIENTMODEL_H

#include <QSqlTableModel>
#include <QVariant>

#include "patientrecord.h"

// 患者表模型（Model 层）：封装 Patient 表的查询、增、改、删。
// 采用 QSqlTableModel + 手动提交策略，所有写操作都通过 submitAll() 提交，
// 提交失败时回滚并返回可读的错误信息，供界面提示。
class PatientModel : public QSqlTableModel
{
    Q_OBJECT
public:
    enum Column {
        IdColumn = 0,
        IdCardColumn,
        NameColumn,
        SexColumn,
        DobColumn,
        HeightColumn,
        WeightColumn,
        MobileColumn,
        AgeColumn,
        CreatedColumn
    };

    explicit PatientModel(QObject *parent = nullptr);

    void refresh();

    bool addPatient(const Patient &patient, QString *error);
    bool updatePatient(const Patient &patient, QString *error);
    bool deletePatient(int patientId, QString *error);

    int rowOfId(int patientId) const;
    static QString friendlySqlError(const QString &rawError);

    QVariant data(const QModelIndex &index, int role) const override;
};

#endif // PATIENTMODEL_H
