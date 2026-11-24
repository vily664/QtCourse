#include "patientdialog.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

PatientDialog::PatientDialog(QWidget *parent)
    : QDialog(parent)
{
    buildUi();
}

void PatientDialog::buildUi()
{
    setWindowTitle(QStringLiteral("编辑患者信息"));
    setMinimumWidth(460);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(26, 20, 26, 18);
    root->setSpacing(10);

    QLabel *title = new QLabel(QStringLiteral("患者基本信息"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    root->addWidget(title);

    QLabel *hint = new QLabel(QStringLiteral("带 * 的字段为必填项，身份证号不允许重复。"), this);
    hint->setObjectName(QStringLiteral("hintLabel"));
    root->addWidget(hint);

    QFormLayout *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(10);

    m_idEdit = new QLineEdit(this);
    m_idEdit->setObjectName(QStringLiteral("idEdit"));
    m_idEdit->setReadOnly(true);
    m_idEdit->setPlaceholderText(QStringLiteral("保存后由数据库自动生成"));

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setObjectName(QStringLiteral("nameEdit"));
    m_nameEdit->setMaxLength(20);
    m_nameEdit->setPlaceholderText(QStringLiteral("必填，例如 张伟"));

    m_idCardEdit = new QLineEdit(this);
    m_idCardEdit->setObjectName(QStringLiteral("idCardEdit"));
    m_idCardEdit->setMaxLength(18);
    m_idCardEdit->setPlaceholderText(QStringLiteral("必填，15 或 18 位身份证号"));

    m_sexCombo = new QComboBox(this);
    m_sexCombo->setObjectName(QStringLiteral("sexCombo"));
    m_sexCombo->addItem(QStringLiteral("男"));
    m_sexCombo->addItem(QStringLiteral("女"));

    m_dobEdit = new QDateEdit(this);
    m_dobEdit->setObjectName(QStringLiteral("dobEdit"));
    m_dobEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    m_dobEdit->setCalendarPopup(true);
    m_dobEdit->setDate(QDate(2000, 1, 1));
    m_dobEdit->setMaximumDate(QDate::currentDate());

    m_heightSpin = new QDoubleSpinBox(this);
    m_heightSpin->setObjectName(QStringLiteral("heightSpin"));
    m_heightSpin->setRange(0.0, 250.0);
    m_heightSpin->setDecimals(1);
    m_heightSpin->setSuffix(QStringLiteral(" cm"));
    m_heightSpin->setValue(0.0);

    m_weightSpin = new QDoubleSpinBox(this);
    m_weightSpin->setObjectName(QStringLiteral("weightSpin"));
    m_weightSpin->setRange(0.0, 300.0);
    m_weightSpin->setDecimals(1);
    m_weightSpin->setSuffix(QStringLiteral(" kg"));
    m_weightSpin->setValue(0.0);

    m_mobileEdit = new QLineEdit(this);
    m_mobileEdit->setObjectName(QStringLiteral("mobileEdit"));
    m_mobileEdit->setMaxLength(11);
    m_mobileEdit->setPlaceholderText(QStringLiteral("必填，11 位手机号"));

    form->addRow(QStringLiteral("ID："), m_idEdit);
    form->addRow(QStringLiteral("姓名 *："), m_nameEdit);
    form->addRow(QStringLiteral("身份证 *："), m_idCardEdit);
    form->addRow(QStringLiteral("性别 *："), m_sexCombo);
    form->addRow(QStringLiteral("出生日期 *："), m_dobEdit);
    form->addRow(QStringLiteral("身高："), m_heightSpin);
    form->addRow(QStringLiteral("体重："), m_weightSpin);
    form->addRow(QStringLiteral("手机号 *："), m_mobileEdit);
    root->addLayout(form);
    root->addSpacing(8);

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addStretch();
    QPushButton *cancelButton = new QPushButton(QStringLiteral("取消"), this);
    cancelButton->setObjectName(QStringLiteral("cancelButton"));
    QPushButton *saveButton = new QPushButton(QStringLiteral("保存"), this);
    saveButton->setObjectName(QStringLiteral("saveButton"));
    saveButton->setStyleSheet(QStringLiteral("QPushButton { background:#2F6FED; color:#FFFFFF; "
                                             "border:1px solid #2F6FED; font-weight:600; padding:6px 26px; }"));
    saveButton->setDefault(true);
    buttons->addWidget(cancelButton);
    buttons->addWidget(saveButton);
    root->addLayout(buttons);

    connect(saveButton, &QPushButton::clicked, this, &PatientDialog::save);
    connect(cancelButton, &QPushButton::clicked, this, &PatientDialog::reject);
}

void PatientDialog::setPatient(const Patient &patient)
{
    m_editMode = true;
    setWindowTitle(QStringLiteral("编辑患者信息 - ID %1").arg(patient.id));
    m_idEdit->setText(QString::number(patient.id));
    m_idCardEdit->setText(patient.idCard);
    m_nameEdit->setText(patient.name);

    const int sexIndex = m_sexCombo->findText(patient.sex);
    m_sexCombo->setCurrentIndex(sexIndex < 0 ? 0 : sexIndex);

    const QDate dob = QDate::fromString(patient.dob, QStringLiteral("yyyy-MM-dd"));
    if (dob.isValid())
        m_dobEdit->setDate(dob);
    m_heightSpin->setValue(patient.height);
    m_weightSpin->setValue(patient.weight);
    m_mobileEdit->setText(patient.mobile);
}

Patient PatientDialog::patient() const
{
    Patient p;
    p.id = m_idEdit->text().toInt();
    p.idCard = m_idCardEdit->text().trimmed();
    p.name = m_nameEdit->text().trimmed();
    p.sex = m_sexCombo->currentText();
    p.dob = m_dobEdit->date().toString(QStringLiteral("yyyy-MM-dd"));
    p.height = m_heightSpin->value();
    p.weight = m_weightSpin->value();
    p.mobile = m_mobileEdit->text().trimmed();
    bool ok = false;
    p.age = PatientValidator::ageFromDob(p.dob, &ok);
    return p;
}

void PatientDialog::save()
{
    const QString error = PatientValidator::validate(patient());
    if (!error.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("输入校验未通过"), error);
        return;
    }
    accept();
}
