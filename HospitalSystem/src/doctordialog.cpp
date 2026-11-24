#include "doctordialog.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlQuery>
#include <QVBoxLayout>

#include "databasemanager.h"

DoctorDialog::DoctorDialog(QWidget *parent)
    : QDialog(parent)
{
    buildUi();
    loadDepartments();
}

void DoctorDialog::buildUi()
{
    setWindowTitle(QStringLiteral("新增医生"));
    setMinimumWidth(420);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(26, 20, 26, 18);
    root->setSpacing(10);

    QLabel *title = new QLabel(QStringLiteral("医生信息"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    root->addWidget(title);

    QFormLayout *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(10);

    m_noEdit = new QLineEdit(this);
    m_noEdit->setObjectName(QStringLiteral("employeeNoEdit"));
    m_noEdit->setMaxLength(20);
    m_noEdit->setPlaceholderText(QStringLiteral("必填，例如 D006"));

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setObjectName(QStringLiteral("doctorNameEdit"));
    m_nameEdit->setMaxLength(20);
    m_nameEdit->setPlaceholderText(QStringLiteral("必填，例如 刘医生"));

    m_deptCombo = new QComboBox(this);
    m_deptCombo->setObjectName(QStringLiteral("departmentCombo"));

    form->addRow(QStringLiteral("工号 *："), m_noEdit);
    form->addRow(QStringLiteral("姓名 *："), m_nameEdit);
    form->addRow(QStringLiteral("所属科室 *："), m_deptCombo);
    root->addLayout(form);
    root->addSpacing(8);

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

    connect(saveButton, &QPushButton::clicked, this, &DoctorDialog::save);
    connect(cancelButton, &QPushButton::clicked, this, &DoctorDialog::reject);
}

void DoctorDialog::loadDepartments()
{
    m_deptCombo->clear();
    QSqlQuery query(DatabaseManager::instance().database());
    if (query.exec(QStringLiteral("SELECT ID, NAME FROM Department ORDER BY ID"))) {
        while (query.next())
            m_deptCombo->addItem(query.value(1).toString(), query.value(0).toInt());
    }
    if (m_deptCombo->count() == 0)
        m_deptCombo->addItem(QStringLiteral("（暂无科室，请先在科室管理中添加）"), -1);
}

QString DoctorDialog::employeeNo() const
{
    return m_noEdit->text().trimmed();
}

QString DoctorDialog::doctorName() const
{
    return m_nameEdit->text().trimmed();
}

int DoctorDialog::departmentId() const
{
    const QVariant data = m_deptCombo->currentData();
    return data.isValid() ? data.toInt() : -1;
}

void DoctorDialog::save()
{
    if (employeeNo().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("输入校验未通过"), QStringLiteral("工号不能为空。"));
        return;
    }
    if (doctorName().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("输入校验未通过"), QStringLiteral("姓名不能为空。"));
        return;
    }
    if (departmentId() < 0) {
        QMessageBox::warning(this, QStringLiteral("输入校验未通过"),
                             QStringLiteral("请先在“科室管理”中添加科室，再新增医生。"));
        return;
    }
    accept();
}
