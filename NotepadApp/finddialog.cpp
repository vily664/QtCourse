#include "finddialog.h"
#include "ui_finddialog.h"

#include <QPushButton>

FindDialog::FindDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::FindDialog)
{
    ui->setupUi(this);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    connect(ui->btnFindNext, &QPushButton::clicked,
            this, &FindDialog::emitFindNext);
    connect(ui->lineEditFind, &QLineEdit::returnPressed,
            this, &FindDialog::emitFindNext);
}

FindDialog::~FindDialog()
{
    delete ui;
}

QString FindDialog::findText() const
{
    return ui->lineEditFind->text();
}

QTextDocument::FindFlags FindDialog::flags() const
{
    QTextDocument::FindFlags f;
    if (ui->chkCaseSensitive->isChecked())
        f |= QTextDocument::FindCaseSensitively;
    if (ui->chkWholeWord->isChecked())
        f |= QTextDocument::FindWholeWords;
    if (ui->radioUp->isChecked())
        f |= QTextDocument::FindBackward;
    return f;
}

void FindDialog::showMessage(const QString &msg)
{
    ui->labelMessage->setText(msg);
    ui->labelMessage->setStyleSheet(QStringLiteral("color: #c0392b;"));
}

void FindDialog::emitFindNext()
{
    ui->labelMessage->clear();
    if (findText().isEmpty())
        return;
    emit findNext(findText(), flags());
}
