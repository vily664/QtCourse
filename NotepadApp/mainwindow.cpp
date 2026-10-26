#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "finddialog.h"
#include "replacedialog.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QColorDialog>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDialog>
#include <QIcon>
#include <QLabel>
#include <QMessageBox>
#include <QMimeData>
#include <QPalette>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStatusBar>
#include <QStyle>
#include <QTextBlock>
#include <QTextCharFormat>
#include <QTextCodec>
#include <QTextCursor>
#include <QTextStream>
#include <QTimer>
#include <QToolBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , labelCursor(nullptr)
    , labelChars(nullptr)
    , findDialog(nullptr)
    , replaceDialog(nullptr)
    , autoSaveTimer(new QTimer(this))
{
    ui->setupUi(this);

    // -----------------------------------------------------------
    // 1. 为 Action 设置图标（来自 qrc 资源，由 Action 编辑器分组）
    // -----------------------------------------------------------
    ui->actionNew->setIcon(QIcon(QStringLiteral(":/icons/new.svg")));
    ui->actionOpen->setIcon(QIcon(QStringLiteral(":/icons/open.svg")));
    ui->actionSave->setIcon(QIcon(QStringLiteral(":/icons/save.svg")));
    ui->actionSaveAs->setIcon(QIcon(QStringLiteral(":/icons/saveas.svg")));
    ui->actionExit->setIcon(QIcon(QStringLiteral(":/icons/exit.svg")));
    ui->actionUndo->setIcon(QIcon(QStringLiteral(":/icons/undo.svg")));
    ui->actionRedo->setIcon(QIcon(QStringLiteral(":/icons/redo.svg")));
    ui->actionCut->setIcon(QIcon(QStringLiteral(":/icons/cut.svg")));
    ui->actionCopy->setIcon(QIcon(QStringLiteral(":/icons/copy.svg")));
    ui->actionPaste->setIcon(QIcon(QStringLiteral(":/icons/paste.svg")));
    ui->actionSelectAll->setIcon(QIcon(QStringLiteral(":/icons/selectall.svg")));
    ui->actionFind->setIcon(QIcon(QStringLiteral(":/icons/find.svg")));
    ui->actionReplace->setIcon(QIcon(QStringLiteral(":/icons/replace.svg")));
    ui->actionFont->setIcon(QIcon(QStringLiteral(":/icons/font.svg")));
    ui->actionFontColor->setIcon(QIcon(QStringLiteral(":/icons/fontcolor.svg")));
    ui->actionBgColor->setIcon(QIcon(QStringLiteral(":/icons/bgcolor.svg")));
    ui->actionWrap->setIcon(QIcon(QStringLiteral(":/icons/wrap.svg")));
    ui->actionToolbar->setIcon(QIcon(QStringLiteral(":/icons/toolbar.svg")));
    ui->actionStatusbar->setIcon(QIcon(QStringLiteral(":/icons/statusbar.svg")));
    ui->actionLineNumber->setIcon(QIcon(QStringLiteral(":/icons/lineno.svg")));
    ui->actionAbout->setIcon(QIcon(QStringLiteral(":/icons/about.svg")));

    // -----------------------------------------------------------
    // 2. 菜单 / 工具栏 Action 信号连接
    // -----------------------------------------------------------
    // 文件
    connect(ui->actionNew, &QAction::triggered, this, &MainWindow::newFile);
    connect(ui->actionOpen, &QAction::triggered, this, &MainWindow::openFile);
    connect(ui->actionSave, &QAction::triggered, this, &MainWindow::saveFile);
    connect(ui->actionSaveAs, &QAction::triggered, this, &MainWindow::saveFileAs);
    connect(ui->actionExit, &QAction::triggered, this, &QWidget::close);
    // 编辑
    connect(ui->actionUndo, &QAction::triggered, ui->textEdit, &QPlainTextEdit::undo);
    connect(ui->actionRedo, &QAction::triggered, ui->textEdit, &QPlainTextEdit::redo);
    connect(ui->actionCut, &QAction::triggered, ui->textEdit, &QPlainTextEdit::cut);
    connect(ui->actionCopy, &QAction::triggered, ui->textEdit, &QPlainTextEdit::copy);
    connect(ui->actionPaste, &QAction::triggered, ui->textEdit, &QPlainTextEdit::paste);
    connect(ui->actionSelectAll, &QAction::triggered, ui->textEdit, &QPlainTextEdit::selectAll);
    connect(ui->actionFind, &QAction::triggered, this, &MainWindow::findText);
    connect(ui->actionReplace, &QAction::triggered, this, &MainWindow::replaceText);
    // 格式
    connect(ui->actionFont, &QAction::triggered, this, &MainWindow::setFont);
    connect(ui->actionFontColor, &QAction::triggered, this, &MainWindow::setFontColor);
    connect(ui->actionBgColor, &QAction::triggered, this, &MainWindow::setBackgroundColor);
    connect(ui->actionWrap, &QAction::toggled, this, &MainWindow::toggleWrap);
    // 视图
    connect(ui->actionToolbar, &QAction::toggled, ui->mainToolBar, &QToolBar::setVisible);
    connect(ui->actionStatusbar, &QAction::toggled, ui->statusBar, &QStatusBar::setVisible);
    connect(ui->actionLineNumber, &QAction::toggled, this, &MainWindow::toggleLineNumber);
    // 帮助
    connect(ui->actionAbout, &QAction::triggered, this, &MainWindow::about);

    // -----------------------------------------------------------
    // 3. 视图类 Action 的初始勾选状态
    // -----------------------------------------------------------
    ui->actionToolbar->setChecked(true);
    ui->actionStatusbar->setChecked(true);
    ui->actionLineNumber->setChecked(true);
    ui->actionWrap->setChecked(false);   // 初始不自动换行（与 .ui 中 NoWrap 一致）

    // -----------------------------------------------------------
    // 4. 编辑类 Action 的使能状态（与编辑器状态联动）
    // -----------------------------------------------------------
    ui->actionUndo->setEnabled(false);
    ui->actionRedo->setEnabled(false);
    ui->actionCut->setEnabled(false);
    ui->actionCopy->setEnabled(false);
    ui->actionPaste->setEnabled(ui->textEdit->canPaste());

    connect(ui->textEdit, &QPlainTextEdit::undoAvailable,
            ui->actionUndo, &QAction::setEnabled);
    connect(ui->textEdit, &QPlainTextEdit::redoAvailable,
            ui->actionRedo, &QAction::setEnabled);
    connect(ui->textEdit, &QPlainTextEdit::copyAvailable,
            ui->actionCut, &QAction::setEnabled);
    connect(ui->textEdit, &QPlainTextEdit::copyAvailable,
            ui->actionCopy, &QAction::setEnabled);
    connect(QApplication::clipboard(), &QClipboard::dataChanged, this, [this]() {
        ui->actionPaste->setEnabled(ui->textEdit->canPaste());
    });

    // -----------------------------------------------------------
    // 5. 状态栏：行列信息 + 字符/行数
    // -----------------------------------------------------------
    labelCursor = new QLabel(this);
    labelChars = new QLabel(this);
    labelCursor->setMinimumWidth(120);
    labelChars->setMinimumWidth(120);
    ui->statusBar->addPermanentWidget(labelCursor);
    ui->statusBar->addPermanentWidget(labelChars);

    connect(ui->textEdit, &QPlainTextEdit::cursorPositionChanged,
            this, &MainWindow::updateCursorInfo);
    connect(ui->textEdit->document(), &QTextDocument::contentsChanged,
            this, &MainWindow::updateCursorInfo);

    // -----------------------------------------------------------
    // 6. 标题随文件修改状态自动变化（[*] 占位符 + setWindowModified）
    // -----------------------------------------------------------
    connect(ui->textEdit->document(), &QTextDocument::modificationChanged,
            this, &QMainWindow::setWindowModified);
    setCurrentFile(QString());

    // -----------------------------------------------------------
    // 7. 定时自动保存（选做）：每 60 秒自动保存已命名文件
    // -----------------------------------------------------------
    autoSaveTimer->setInterval(60 * 1000);
    connect(autoSaveTimer, &QTimer::timeout, this, &MainWindow::autoSave);
    autoSaveTimer->start();

    updateCursorInfo();
}

MainWindow::~MainWindow()
{
    delete ui;
}

// =================================================================
// 文件操作
// =================================================================
void MainWindow::newFile()
{
    if (!maybeSave())
        return;
    ui->textEdit->clear();
    setCurrentFile(QString());
    ui->statusBar->showMessage(tr("已新建文件"), 2000);
}

void MainWindow::openFile()
{
    if (!maybeSave())
        return;

    QString fileName = QFileDialog::getOpenFileName(
        this, tr("打开文件"), QString(),
        tr("文本文件 (*.txt *.cpp *.h *.c *.py *.md *.html *.js);;所有文件 (*)"));
    if (fileName.isEmpty())
        return;

    loadFile(fileName);
}

bool MainWindow::loadFile(const QString &fileName)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, tr("打开失败"),
                             tr("无法打开文件：\n%1\n%2")
                                 .arg(fileName, file.errorString()));
        return false;
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);
    QByteArray data = file.readAll();
    file.close();
    // 优先按 UTF-8（含 BOM 自动识别）解码，保证中文不乱码
    QTextCodec *codec = QTextCodec::codecForUtfText(data, QTextCodec::codecForName("UTF-8"));
    ui->textEdit->setPlainText(codec->toUnicode(data));
    QApplication::restoreOverrideCursor();

    setCurrentFile(fileName);
    ui->statusBar->showMessage(tr("已打开：%1").arg(strippedName(fileName)), 3000);
    return true;
}

bool MainWindow::saveFile()
{
    if (curFile.isEmpty())
        return saveFileAs();
    return saveToFile(curFile);
}

bool MainWindow::saveFileAs()
{
    QString initial = curFile.isEmpty() ? QStringLiteral("未命名.txt") : curFile;
    QString fileName = QFileDialog::getSaveFileName(
        this, tr("另存为"), initial,
        tr("文本文件 (*.txt);;所有文件 (*)"));
    if (fileName.isEmpty())
        return false;
    return saveToFile(fileName);
}

bool MainWindow::saveToFile(const QString &fileName)
{
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, tr("保存失败"),
                             tr("无法写入文件：\n%1\n%2")
                                 .arg(fileName, file.errorString()));
        return false;
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);
    QTextStream out(&file);
    out.setCodec("UTF-8");
    out << ui->textEdit->toPlainText();
    QApplication::restoreOverrideCursor();
    file.close();

    setCurrentFile(fileName);
    ui->statusBar->showMessage(tr("已保存：%1").arg(strippedName(fileName)), 3000);
    return true;
}

bool MainWindow::maybeSave()
{
    if (!ui->textEdit->document()->isModified())
        return true;

    const QString shown = curFile.isEmpty() ? tr("未命名") : strippedName(curFile);
    QMessageBox::StandardButton ret = QMessageBox::warning(
        this, tr("未保存的修改"),
        tr("“%1”已被修改，是否保存更改？").arg(shown),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);

    if (ret == QMessageBox::Save)
        return saveFile();
    if (ret == QMessageBox::Cancel)
        return false;
    return true;
}

void MainWindow::setCurrentFile(const QString &fileName)
{
    curFile = fileName;
    ui->textEdit->document()->setModified(false);
    setWindowModified(false);
    const QString shownName = curFile.isEmpty() ? tr("未命名") : strippedName(curFile);
    setWindowTitle(tr("%1[*] - 简单文本编辑器").arg(shownName));
}

QString MainWindow::strippedName(const QString &fullFileName)
{
    return QFileInfo(fullFileName).fileName();
}

// =================================================================
// 编辑操作
// =================================================================
void MainWindow::findText()
{
    if (!findDialog) {
        findDialog = new FindDialog(this);
        connect(findDialog, &FindDialog::findNext,
                this, &MainWindow::onFindRequested);
    }
    findDialog->show();
    findDialog->raise();
    findDialog->activateWindow();
}

void MainWindow::replaceText()
{
    if (!replaceDialog) {
        replaceDialog = new ReplaceDialog(this);
        connect(replaceDialog, &ReplaceDialog::findNext,
                this, &MainWindow::onReplaceFindRequested);
        connect(replaceDialog, &ReplaceDialog::replaceOne, this, &MainWindow::doReplace);
        connect(replaceDialog, &ReplaceDialog::replaceAll, this, &MainWindow::doReplaceAll);
    }
    replaceDialog->show();
    replaceDialog->raise();
    replaceDialog->activateWindow();
}

// =================================================================
// 查找 / 替换实现
// =================================================================
void MainWindow::onFindRequested(const QString &text, QTextDocument::FindFlags flags)
{
    if (!doFind(text, flags) && findDialog)
        findDialog->showMessage(tr("未找到“%1”").arg(text));
}

void MainWindow::onReplaceFindRequested(const QString &text, QTextDocument::FindFlags flags)
{
    if (!doFind(text, flags) && replaceDialog)
        replaceDialog->showMessage(tr("未找到“%1”").arg(text));
}

bool MainWindow::doFind(const QString &text, QTextDocument::FindFlags flags)
{
    if (text.isEmpty())
        return false;

    QTextDocument *doc = ui->textEdit->document();
    QTextCursor cursor = ui->textEdit->textCursor();

    // 查找起点：若当前有选区，则从选区之后（向后）或之前（向前）开始，避免停在原处
    QTextCursor searchStart = cursor;
    if (cursor.hasSelection()) {
        if (flags & QTextDocument::FindBackward)
            searchStart.setPosition(cursor.selectionStart());
        else
            searchStart.setPosition(cursor.selectionEnd());
    }

    QTextCursor found = doc->find(text, searchStart, flags);

    // 未找到时从头（或从尾）循环查找一次
    if (found.isNull()) {
        QTextCursor wrapStart =
            (flags & QTextDocument::FindBackward) ? QTextCursor(doc->end())
                                                  : QTextCursor(doc->begin());
        found = doc->find(text, wrapStart, flags);
    }

    if (found.isNull())
        return false;

    ui->textEdit->setTextCursor(found);
    return true;
}

void MainWindow::doReplace(const QString &text, const QString &replacement,
                           QTextDocument::FindFlags flags)
{
    if (text.isEmpty())
        return;

    QTextCursor cursor = ui->textEdit->textCursor();
    // 若当前选中的正是要查找的文本，先替换
    if (cursor.hasSelection() && cursor.selectedText() == text)
        cursor.insertText(replacement);

    // 继续查找下一处
    if (!doFind(text, flags)) {
        if (replaceDialog)
            replaceDialog->showMessage(tr("未找到“%1”").arg(text));
        else
            QMessageBox::information(this, tr("替换"), tr("未找到“%1”").arg(text));
    }
}

void MainWindow::doReplaceAll(const QString &text, const QString &replacement,
                              QTextDocument::FindFlags flags)
{
    if (text.isEmpty())
        return;

    QTextDocument *doc = ui->textEdit->document();
    QTextCursor cursor(doc);
    cursor.beginEditBlock();

    int count = 0;
    QTextCursor found = doc->find(text, cursor, flags);
    while (!found.isNull()) {
        const int start = found.selectionStart();
        found.insertText(replacement);

        // 下一次查找起点：向后查找从替换后文本之后开始，向前查找从原选区之前开始
        int nextPos = (flags & QTextDocument::FindBackward)
                          ? qMax(0, start - 1)
                          : (start + replacement.length());
        QTextCursor next(doc);
        next.setPosition(qMin(nextPos, doc->characterCount() - 1));
        found = doc->find(text, next, flags);
        ++count;
    }
    cursor.endEditBlock();

    const QString msg = tr("共替换 %1 处").arg(count);
    if (replaceDialog)
        replaceDialog->showMessage(msg);
    else
        QMessageBox::information(this, tr("替换"), msg);
}

// =================================================================
// 格式操作
// =================================================================
void MainWindow::setFont()
{
    bool ok = false;
    QFont font = QFontDialog::getFont(&ok, ui->textEdit->font(),
                                      this, tr("选择字体"));
    if (ok)
        ui->textEdit->setFont(font);
}

void MainWindow::setFontColor()
{
    QColor color = QColorDialog::getColor(
        ui->textEdit->currentCharFormat().foreground().color(),
        this, tr("选择字体颜色"));
    if (!color.isValid())
        return;

    QTextCursor cursor = ui->textEdit->textCursor();
    if (cursor.hasSelection()) {
        // 对选中的文本设置颜色
        QTextCharFormat fmt;
        fmt.setForeground(color);
        cursor.mergeCharFormat(fmt);
    } else {
        // 无选区：设置后续输入文字的颜色
        QTextCharFormat fmt;
        fmt.setForeground(color);
        ui->textEdit->mergeCurrentCharFormat(fmt);
    }
}

void MainWindow::setBackgroundColor()
{
    QColor color = QColorDialog::getColor(
        ui->textEdit->viewport()->palette().color(QPalette::Base),
        this, tr("选择编辑器背景颜色"));
    if (!color.isValid())
        return;

    QPalette p = ui->textEdit->viewport()->palette();
    p.setColor(QPalette::Base, color);
    ui->textEdit->viewport()->setPalette(p);
    ui->textEdit->viewport()->update();
}

void MainWindow::toggleWrap(bool checked)
{
    ui->textEdit->setLineWrapMode(checked ? QPlainTextEdit::WidgetWidth
                                          : QPlainTextEdit::NoWrap);
    ui->statusBar->showMessage(checked ? tr("已开启自动换行")
                                       : tr("已关闭自动换行"), 2000);
}

// =================================================================
// 视图操作
// =================================================================
void MainWindow::toggleLineNumber(bool checked)
{
    ui->textEdit->setLineNumberVisible(checked);
    ui->statusBar->showMessage(checked ? tr("已显示行号")
                                       : tr("已隐藏行号"), 2000);
}

// =================================================================
// 帮助
// =================================================================
void MainWindow::about()
{
    QMessageBox::about(
        this, tr("关于 简单文本编辑器"),
        tr("<h3>简单文本编辑器</h3>"
           "<p>Qt 应用程序开发课程 实验二。</p>"
           "<p>支持文件新建/打开/保存/另存为、查找/替换、"
           "撤销/重做、字体/颜色/背景设置、自动换行、"
           "行号显示、定时自动保存等功能。</p>"
           "<p>Qt 版本：%1</p>").arg(QString::fromLatin1(qVersion())));
}

// =================================================================
// 状态栏
// =================================================================
void MainWindow::updateCursorInfo()
{
    if (!labelCursor)
        return;

    QTextCursor cursor = ui->textEdit->textCursor();
    const int line = cursor.blockNumber() + 1;
    const int col = cursor.columnNumber() + 1;
    const int chars = ui->textEdit->document()->characterCount() - 1;
    const int lines = ui->textEdit->document()->blockCount();

    labelCursor->setText(tr("行 %1, 列 %2").arg(line).arg(col));
    labelChars->setText(tr("字符 %1, 行数 %2").arg(chars).arg(lines));
}

// =================================================================
// 定时自动保存（选做）
// =================================================================
void MainWindow::autoSave()
{
    // 只对已命名的文件自动保存；未命名文件不打扰用户
    if (curFile.isEmpty())
        return;
    if (!ui->textEdit->document()->isModified())
        return;
    if (saveFile())
        ui->statusBar->showMessage(tr("已自动保存：%1")
                                       .arg(strippedName(curFile)), 3000);
}

// =================================================================
// 关闭事件：未保存时提示
// =================================================================
void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave())
        event->accept();
    else
        event->ignore();
}
