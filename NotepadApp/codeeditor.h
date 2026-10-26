#ifndef CODEEDITOR_H
#define CODEEDITOR_H

#include <QPlainTextEdit>

class QPaintEvent;
class QResizeEvent;
class QSize;
class QWidget;

class CodeEditor;

/**
 * 行号区域控件：绘制在编辑器左侧，显示每行的行号。
 * 该控件只负责显示行号，真正的编辑功能由 CodeEditor 完成。
 */
class LineNumberArea : public QWidget
{
public:
    explicit LineNumberArea(CodeEditor *editor);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    CodeEditor *codeEditor;
};

/**
 * 自定义文本编辑控件：从 QPlainTextEdit 派生，
 * 在左侧增加一个行号区域，实现行号显示功能。
 * 通过在 UI 设计器中使用 promote 操作替换为普通 QPlainTextEdit。
 */
class CodeEditor : public QPlainTextEdit
{
    Q_OBJECT

public:
    explicit CodeEditor(QWidget *parent = nullptr);

    /** 设置是否显示行号 */
    void setLineNumberVisible(bool visible);
    bool isLineNumberVisible() const { return m_lineNumberVisible; }

    /** 行号区域绘制事件（由 LineNumberArea 回调） */
    void lineNumberAreaPaintEvent(QPaintEvent *event);

    /** 计算行号区域需要的宽度（根据最大行号位数） */
    int lineNumberAreaWidth();

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void updateLineNumberAreaWidth(int newBlockCount);
    void updateLineNumberArea(const QRect &rect, int dy);
    void updateCursorPosition();

private:
    QWidget *lineNumberArea;
    bool m_lineNumberVisible;
};

#endif // CODEEDITOR_H
