#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTextDocument>

class QLabel;
class QTimer;
class FindDialog;
class ReplaceDialog;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

/**
 * 简单文本编辑器主窗口：
 *  - 文件：新建 / 打开 / 保存 / 另存为
 *  - 编辑：撤销 / 重做 / 剪切 / 复制 / 粘贴 / 全选 / 查找 / 替换
 *  - 格式：字体 / 字体颜色 / 背景色 / 自动换行
 *  - 视图：工具栏 / 状态栏 / 行号
 *  - 状态栏显示光标行列与字符数；标题随修改状态自动加"*"
 *  - 关闭未保存文件时提示；支持定时自动保存（选做）
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    // 文件
    void newFile();
    void openFile();
    bool saveFile();
    bool saveFileAs();

    // 编辑
    void findText();
    void replaceText();

    // 格式
    void setFont();
    void setFontColor();
    void setBackgroundColor();
    void toggleWrap(bool checked);

    // 视图
    void toggleLineNumber(bool checked);

    // 帮助
    void about();

    // 状态栏
    void updateCursorInfo();

    // 定时自动保存
    void autoSave();

    // 查找 / 替换执行
    bool doFind(const QString &text, QTextDocument::FindFlags flags);
    void doReplace(const QString &text, const QString &replacement,
                   QTextDocument::FindFlags flags);
    void doReplaceAll(const QString &text, const QString &replacement,
                      QTextDocument::FindFlags flags);
    // 查找对话框发出的"查找"请求（未找到时在对话框内提示）
    void onFindRequested(const QString &text, QTextDocument::FindFlags flags);
    void onReplaceFindRequested(const QString &text, QTextDocument::FindFlags flags);

private:
    bool maybeSave();
    bool loadFile(const QString &fileName);
    bool saveToFile(const QString &fileName);
    void setCurrentFile(const QString &fileName);
    QString strippedName(const QString &fullFileName);

    Ui::MainWindow *ui;

    QString curFile;           // 当前文件完整路径（空表示未命名）
    QLabel *labelCursor;       // 状态栏：行列信息
    QLabel *labelChars;        // 状态栏：字符/行数信息
    FindDialog *findDialog;
    ReplaceDialog *replaceDialog;
    QTimer *autoSaveTimer;
};

#endif // MAINWINDOW_H
