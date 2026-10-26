#ifndef FINDDIALOG_H
#define FINDDIALOG_H

#include <QDialog>
#include <QTextDocument>

namespace Ui {
class FindDialog;
}

/**
 * 查找对话框：输入查找内容，选择查找选项（区分大小写、
 * 全词匹配、向上/向下查找），点击"查找下一个"后发出
 * findNext 信号，由主窗口执行实际查找。
 */
class FindDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FindDialog(QWidget *parent = nullptr);
    ~FindDialog() override;

    /** 当前输入的查找内容 */
    QString findText() const;

    /** 根据选项组合出的查找标志 */
    QTextDocument::FindFlags flags() const;

    /** 在对话框底部显示提示信息（如"未找到"） */
    void showMessage(const QString &msg);

signals:
    void findNext(const QString &text, QTextDocument::FindFlags flags);

private slots:
    void emitFindNext();

private:
    Ui::FindDialog *ui;
};

#endif // FINDDIALOG_H
