#ifndef PATIENTDIALOG_H
#define PATIENTDIALOG_H

#include <QDialog>

#include "patientrecord.h"

class QLineEdit;
class QComboBox;
class QDateEdit;
class QDoubleSpinBox;

// 新增 / 编辑患者信息对话框。
// 保存前统一调用 PatientValidator::validate() 校验必填字段与格式，
// 校验不通过时对话框不关闭，把具体原因提示给用户。
class PatientDialog : public QDialog
{
    Q_OBJECT
public:
    explicit PatientDialog(QWidget *parent = nullptr);

    void setPatient(const Patient &patient);
    Patient patient() const;
    bool isEditMode() const { return m_editMode; }

public slots:
    void save();

private:
    void buildUi();

    bool m_editMode = false;
    QLineEdit *m_idEdit = nullptr;
    QLineEdit *m_idCardEdit = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QComboBox *m_sexCombo = nullptr;
    QDateEdit *m_dobEdit = nullptr;
    QDoubleSpinBox *m_heightSpin = nullptr;
    QDoubleSpinBox *m_weightSpin = nullptr;
    QLineEdit *m_mobileEdit = nullptr;
};

#endif // PATIENTDIALOG_H
