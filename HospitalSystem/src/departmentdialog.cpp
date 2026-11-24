#include "departmentdialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

DepartmentDialog::DepartmentDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("新增科室"));
    setMinimumWidth(380);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(26, 20, 26, 18);
    root->setSpacing(12);

    QLabel *title = new QLabel(QStringLiteral("科室信息"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    root->addWidget(title);

    QHBoxLayout *row = new QHBoxLayout;
    row->addWidget(new QLabel(QStringLiteral("科室名称 *："), this));
    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setObjectName(QStringLiteral("departmentNameEdit"));
    m_nameEdit->setMaxLength(30);
    m_nameEdit->setPlaceholderText(QStringLiteral("例如 康复科"));
    row->addWidget(m_nameEdit, 1);
    root->addLayout(row);

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addStretch();
    QPushButton *cancelButton = new QPushButton(QStringLiteral("取消"), this);
    QPushButton *saveButton = new QPushButton(QStringLiteral("保存"), this);
    saveButton->setStyleSheet(QStringLiteral("QPushButton { background:#2F6FED; color:#FFFFFF; "
                                             "border:1px solid #2F6FED; font-weight:600; padding:6px 26px; }"));
    saveButton->setDefault(true);
    buttons->addWidget(cancelButton);
    buttons->addWidget(saveButton);
    root->addLayout(buttons);

    connect(saveButton, &QPushButton::clicked, this, &DepartmentDialog::save);
    connect(cancelButton, &QPushButton::clicked, this, &DepartmentDialog::reject);
}

QString DepartmentDialog::departmentName() const
{
    return m_nameEdit->text().trimmed();
}

void DepartmentDialog::save()
{
    if (departmentName().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("输入校验未通过"), QStringLiteral("科室名称不能为空。"));
        return;
    }
    accept();
}
