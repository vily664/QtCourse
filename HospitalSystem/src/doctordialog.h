#ifndef DOCTORDIALOG_H
#define DOCTORDIALOG_H

#include <QDialog>

class QLineEdit;
class QComboBox;

// 新增医生对话框：工号 + 姓名 + 所属科室（科室下拉框的数据来自 Department 表）
class DoctorDialog : public QDialog
{
    Q_OBJECT
public:
    explicit DoctorDialog(QWidget *parent = nullptr);

    QString employeeNo() const;
    QString doctorName() const;
    int departmentId() const;

public slots:
    void save();

private:
    void buildUi();
    void loadDepartments();

    QLineEdit *m_noEdit = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QComboBox *m_deptCombo = nullptr;
};

#endif // DOCTORDIALOG_H
