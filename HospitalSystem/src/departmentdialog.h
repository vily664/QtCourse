#ifndef DEPARTMENTDIALOG_H
#define DEPARTMENTDIALOG_H

#include <QDialog>

class QLineEdit;

// 新增科室对话框
class DepartmentDialog : public QDialog
{
    Q_OBJECT
public:
    explicit DepartmentDialog(QWidget *parent = nullptr);
    QString departmentName() const;

public slots:
    void save();

private:
    QLineEdit *m_nameEdit = nullptr;
};

#endif // DEPARTMENTDIALOG_H
