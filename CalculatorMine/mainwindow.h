#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

/**
 * @brief 带键盘事件的计算器主窗口
 *
 * 设计要点：
 *  1. 鼠标点击与键盘输入都调用同一套私有处理函数（inputDigit / inputDot /
 *     inputOperator / equals / backspace / clearAll / negate / percent），
 *     保证两种输入方式行为一致；
 *  2. 通过安装全局事件过滤器捕获键盘事件，无需焦点即可用键盘操作；
 *  3. 用 m_firstOperand / m_operator / m_currentInput 三个状态量管理
 *     第一操作数、操作符与当前输入，支持连续运算与计算结果后继续输入。
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    // 供 --selftest 自动化测试使用：注入一次按键并返回当前显示文本
    QString feedKey(int key);
    QString displayText() const;    // 当前显示区文本
    QString expressionText() const; // 当前表达式区文本

protected:
    // 全局事件过滤器：捕获所有键盘事件，实现键盘输入
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    // 与界面按钮关联的槽函数（信号与槽）
    void on_btn0_clicked()          { inputDigit(QStringLiteral("0")); }
    void on_btn1_clicked()          { inputDigit(QStringLiteral("1")); }
    void on_btn2_clicked()          { inputDigit(QStringLiteral("2")); }
    void on_btn3_clicked()          { inputDigit(QStringLiteral("3")); }
    void on_btn4_clicked()          { inputDigit(QStringLiteral("4")); }
    void on_btn5_clicked()          { inputDigit(QStringLiteral("5")); }
    void on_btn6_clicked()          { inputDigit(QStringLiteral("6")); }
    void on_btn7_clicked()          { inputDigit(QStringLiteral("7")); }
    void on_btn8_clicked()          { inputDigit(QStringLiteral("8")); }
    void on_btn9_clicked()          { inputDigit(QStringLiteral("9")); }
    void on_btnDot_clicked()        { inputDot(); }
    void on_btnAdd_clicked()        { inputOperator(QLatin1String("+")); }
    void on_btnSubtract_clicked()   { inputOperator(QLatin1String("-")); }
    void on_btnMultiply_clicked()   { inputOperator(QLatin1String("*")); }
    void on_btnDivide_clicked()     { inputOperator(QLatin1String("/")); }
    void on_btnEquals_clicked()     { equals(); }
    void on_btnBackspace_clicked()  { backspace(); }
    void on_btnClear_clicked()      { clearAll(); }
    void on_btnNegate_clicked()     { negate(); }
    void on_btnPercent_clicked()    { percent(); }

private:
    // ---- 核心计算逻辑（鼠标与键盘共用） ----
    void inputDigit(const QString &digit);      // 输入数字
    void inputDot();                            // 输入小数点
    void inputOperator(const QString &op);      // 输入操作符
    void equals();                              // 执行计算（= / 回车）
    void backspace();                           // 退格
    void clearAll();                            // 全部清除（C）
    void negate();                              // 正负号切换（±）
    void percent();                             // 百分号（%）

    bool handleKeyEvent(QKeyEvent *event);      // 键盘按键映射到上述处理函数
    QString compute(double a, const QString &op, double b, bool *ok); // 四则运算
    QString displaySymbol(const QString &op) const; // 内部操作符 -> 界面符号
    void resetError();                          // 清除错误状态
    void updateViews();                         // 刷新显示区与表达式区

    Ui::MainWindow *ui;

    // ---- 计算器状态 ----
    QString m_firstOperand;   // 第一操作数（已确认的数值）
    QString m_operator;       // 当前操作符（+ - * /）
    QString m_currentInput;    // 当前正在输入的数 / 显示值
    QString m_expression;     // 表达式区文本（如 12 + 34 =）
    bool    m_waitingForOperand = false; // 刚按下操作符，等待输入第二操作数
    bool    m_justCalculated  = false;   // 刚按下 =，新输入将开始新一轮计算
    bool    m_error           = false;    // 是否处于错误状态（如除数为 0）
};

#endif // MAINWINDOW_H