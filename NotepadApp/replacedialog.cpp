#include "replacedialog.h"
#include "ui_replacedialog.h"

#include <QPushButton>

ReplaceDialog::ReplaceDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ReplaceDialog)
{
    ui->setupUi(this);
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    connect(ui->btnFindNext, &QPushButton::clicked,
            this, &ReplaceDialog::emitFindNext);
    connect(ui->btnReplace, &QPushButton::clicked,
            this, &ReplaceDialog::emitReplace);
    connect(ui->btnReplaceAll, &QPushButton::clicked,
            this, &ReplaceDialog::emitReplaceAll);
    connect(ui->lineEditFind, &QLineEdit::returnPressed,
            this, &ReplaceDialog::emitFindNext);
}

ReplaceDialog::~ReplaceDialog()
{
    delete ui;
}

QString ReplaceDialog::findText() const
{
    return ui->lineEditFind->text();
}

QString ReplaceDialog::replaceText() const
{
    return ui->lineEditReplace->text();
}

QTextDocument::FindFlags ReplaceDialog::flags() const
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

void ReplaceDialog::showMessage(const QString &msg)
{
    ui->labelMessage->setText(msg);
    ui->labelMessage->setStyleSheet(QStringLiteral("color: #c0392b;"));
}

void ReplaceDialog::emitFindNext()
{
    ui->labelMessage->clear();
    if (findText().isEmpty())
        return;
    emit findNext(findText(), flags());
}

void ReplaceDialog::emitReplace()
{
    ui->labelMessage->clear();
    if (findText().isEmpty())
        return;
    emit replaceOne(findText(), ui->lineEditReplace->text(), flags());
}

void ReplaceDialog::emitReplaceAll()
{
    ui->labelMessage->clear();
    if (findText().isEmpty())
        return;
    emit replaceAll(findText(), ui->lineEditReplace->text(), flags());
}
