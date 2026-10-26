#ifndef REPLACEDIALOG_H
#define REPLACEDIALOG_H

#include <QDialog>
#include <QTextDocument>

namespace Ui {
class ReplaceDialog;
}

/**
 * 替换对话框：在查找的基础上增加"替换为"输入框，
 * 支持单个替换、全部替换，以及向上/向下查找。
 */
class ReplaceDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ReplaceDialog(QWidget *parent = nullptr);
    ~ReplaceDialog() override;

    QString findText() const;
    QString replaceText() const;
    QTextDocument::FindFlags flags() const;
    void showMessage(const QString &msg);

signals:
    void findNext(const QString &text, QTextDocument::FindFlags flags);
    void replaceOne(const QString &text, const QString &replacement,
                    QTextDocument::FindFlags flags);
    void replaceAll(const QString &text, const QString &replacement,
                    QTextDocument::FindFlags flags);

private slots:
    void emitFindNext();
    void emitReplace();
    void emitReplaceAll();

private:
    Ui::ReplaceDialog *ui;
};

#endif // REPLACEDIALOG_H
