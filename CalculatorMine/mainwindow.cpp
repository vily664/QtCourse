#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QApplication>
#include <QKeyEvent>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // 安装全局事件过滤器：无论焦点在哪个控件上，都能响应键盘输入
    qApp->installEventFilter(this);

    // 初始显示
    clearAll();
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ---------------------------------------------------------------------------
// 界面刷新
// ---------------------------------------------------------------------------

void MainWindow::updateViews()
{
    ui->display->setText(m_currentInput);
    ui->expressionLabel->setText(m_expression);
}

QString MainWindow::displayText() const
{
    return ui->display->text();
}

QString MainWindow::expressionText() const
{
    return ui->expressionLabel->text();
}

// ---------------------------------------------------------------------------
// 核心计算逻辑（鼠标点击与键盘输入共用同一套处理函数）
// ---------------------------------------------------------------------------

// 输入数字：管理前导 0、新一轮输入、位数上限
void MainWindow::inputDigit(const QString &digit)
{
    if (digit.isEmpty())
        return;
    if (m_error)
        clearAll();          // 错误后输入数字：先复位再开始新输入

    if (m_justCalculated) {
        // 刚按完 = ：新输入的数字开启新一轮计算
        m_currentInput = digit;
        m_justCalculated = false;
        m_waitingForOperand = false;
        m_expression.clear();
    } else if (m_waitingForOperand) {
        // 刚按过操作符：开始输入第二操作数
        m_currentInput = digit;
        m_waitingForOperand = false;
    } else if (m_currentInput == QLatin1String("0")) {
        // 去掉前导 0（0 7 -> 7）
        m_currentInput = digit;
    } else {
        if (m_currentInput.length() >= 16)
            return;          // 限制位数，防止显示溢出
        m_currentInput += digit;
    }
    updateViews();
}

// 输入小数点：同一操作数只允许出现一个小数点
void MainWindow::inputDot()
{
    if (m_error)
        clearAll();

    if (m_justCalculated) {
        m_currentInput = QLatin1String("0.");
        m_justCalculated = false;
        m_waitingForOperand = false;
        m_expression.clear();
    } else if (m_waitingForOperand) {
        m_currentInput = QLatin1String("0.");
        m_waitingForOperand = false;
    } else if (!m_currentInput.contains(QLatin1Char('.'))) {
        // 已包含小数点时直接忽略，避免出现 1.2.3 这样的非法数字
        if (m_currentInput.length() >= 16)
            return;
        m_currentInput += QLatin1Char('.');
    }
    updateViews();
}

// 输入操作符：管理第一操作数、连续操作符替换、连续运算
void MainWindow::inputOperator(const QString &op)
{
    if (m_error)
        clearAll();
    if (op.isEmpty())
        return;

    if (m_operator.isEmpty()) {
        // 第一次按操作符：保存第一操作数
        m_firstOperand = m_currentInput;
        m_operator = op;
        m_waitingForOperand = true;
        m_expression = m_firstOperand + QLatin1Char(' ') + displaySymbol(m_operator);
    } else if (m_waitingForOperand) {
        // 连续按操作符（如 5 + - 3）：替换上一个操作符
        m_operator = op;
        m_expression = m_firstOperand + QLatin1Char(' ') + displaySymbol(m_operator);
    } else {
        // 已有第二操作数：先计算中间结果，实现连续运算（5 + 3 + 2 -> 8 + 2）
        bool ok = false;
        const QString result = compute(m_firstOperand.toDouble(), m_operator,
                                       m_currentInput.toDouble(), &ok);
        if (!ok)
            return;          // 除零等错误已在 compute 中处理
        m_firstOperand = result;
        m_operator = op;
        m_waitingForOperand = true;
        m_expression = m_firstOperand + QLatin1Char(' ') + displaySymbol(m_operator);
    }
    updateViews();
}

// 按下 =（或回车）：执行计算
void MainWindow::equals()
{
    if (m_error)
        return;

    if (m_operator.isEmpty()) {
        // 只有数字没有操作符：仅确认当前值，便于后续继续运算
        m_firstOperand = m_currentInput;
        m_justCalculated = true;
        updateViews();
        return;
    }

    QString secondText = m_currentInput;
    double b = m_currentInput.toDouble();
    if (m_waitingForOperand) {
        // 刚按完操作符就按 =：第二操作数取第一操作数（5 + = 得 10）
        secondText = m_firstOperand;
        b = m_firstOperand.toDouble();
    }

    bool ok = false;
    const QString result = compute(m_firstOperand.toDouble(), m_operator, b, &ok);
    if (!ok)
        return;

    // 记录完整表达式：12 + 34 =
    m_expression = m_firstOperand + QLatin1Char(' ')
                 + displaySymbol(m_operator) + QLatin1Char(' ')
                 + secondText + QLatin1Char(' ');
    m_currentInput = result;
    m_firstOperand = result;  // 结果作为下一次运算的第一操作数
    m_operator.clear();
    m_waitingForOperand = false;
    m_justCalculated = true;  // 计算完成，新输入将开启新一轮
    updateViews();
}

// 退格：支持输入过程中删除、撤销操作符、计算完成后复位
void MainWindow::backspace()
{
    if (m_error) {
        clearAll();
        return;
    }

    if (m_justCalculated) {
        // 计算完成后按退格：当作开始新输入
        clearAll();
        return;
    }

    if (m_waitingForOperand && !m_operator.isEmpty()) {
        // 刚按过操作符：退格撤销操作符，回到第一操作数
        m_operator.clear();
        m_waitingForOperand = false;
        m_currentInput = m_firstOperand;
        m_expression.clear();
        updateViews();
        return;
    }

    // 正常输入过程中退格：删除最后一位
    if (m_currentInput.length() > 1) {
        m_currentInput.chop(1);
    } else {
        m_currentInput = QLatin1String("0");
    }
    updateViews();
}

// 全部清除（C / Delete / Esc）
void MainWindow::clearAll()
{
    m_firstOperand.clear();
    m_operator.clear();
    m_currentInput = QLatin1String("0");
    m_waitingForOperand = false;
    m_justCalculated = false;
    m_error = false;
    m_expression.clear();
    updateViews();
}

// 正负号切换（±）：翻转当前输入数值的符号
void MainWindow::negate()
{
    if (m_error)
        return;

    // 0 不需要切换符号
    if (m_currentInput == QLatin1String("0"))
        return;

    if (m_currentInput.startsWith(QLatin1Char('-'))) {
        // 负数转正数：去掉负号
        m_currentInput = m_currentInput.mid(1);
    } else {
        // 正数转负数：加负号
        m_currentInput = QLatin1Char('-') + m_currentInput;
    }
    updateViews();
}

// 百分号（%）：将当前数值除以 100
// 例如输入 50 后按 %，显示 0.5
void MainWindow::percent()
{
    if (m_error)
        return;

    double val = m_currentInput.toDouble();
    val = val / 100.0;
    // 使用 'g' 格式保留最多 12 位有效数字，避免浮点误差
    m_currentInput = QString::number(val, 'g', 12);
    updateViews();
}

// 错误状态复位（等价于全部清除）
void MainWindow::resetError()
{
    clearAll();
}

// ---------------------------------------------------------------------------
// 四则运算与格式化
// ---------------------------------------------------------------------------

QString MainWindow::compute(double a, const QString &op, double b, bool *ok)
{
    *ok = true;
    double r = 0.0;

    if (op == QLatin1String("+")) {
        r = a + b;
    } else if (op == QLatin1String("-")) {
        r = a - b;
    } else if (op == QLatin1String("*")) {
        r = a * b;
    } else if (op == QLatin1String("/")) {
        if (qFuzzyIsNull(b)) {
            // 除数为 0：进入错误状态，显示提示
            m_error = true;
            m_justCalculated = true;
            m_waitingForOperand = false;
            m_operator.clear();
            m_firstOperand.clear();
            m_expression.clear();
            m_currentInput = QStringLiteral("\u9664\u6570\u4E0D\u80FD\u4E3A 0"); // 除数不能为 0
            *ok = false;
            updateViews();
            return QString();
        }
        r = a / b;
    } else {
        *ok = false;
        return QString();
    }

    // 'g' 格式保留最多 12 位有效数字，避免浮点误差（0.1 + 0.2 显示为 0.3）
    QString s = QString::number(r, 'g', 12);
    // 去掉科学计数法中的 '+'（1e+20 显示为 1e20），保持显示整洁
    s.replace(QLatin1String("e+"), QLatin1String("e"));
    return s;
}

QString MainWindow::displaySymbol(const QString &op) const
{
    // 使用 \u 转义，避免源码字符集（GBK/UTF-8）差异导致乱码
    if (op == QLatin1String("*"))
        return QStringLiteral("\u00D7");   // ×
    if (op == QLatin1String("/"))
        return QStringLiteral("\u00F7");   // ÷
    return op;
}

// ---------------------------------------------------------------------------
// 键盘事件处理
// ---------------------------------------------------------------------------

// 全局事件过滤器：捕获键盘按下事件，统一映射到核心处理函数
bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::KeyPress) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
        if (handleKeyEvent(keyEvent))
            return true;    // 已消费，不再向下传递
    }
    return QMainWindow::eventFilter(watched, event);
}

// 按键映射：与鼠标点击调用完全相同的处理函数，保证输入行为一致
bool MainWindow::handleKeyEvent(QKeyEvent *event)
{
    // 带有 Ctrl / Alt / Meta 的组合键（如 Ctrl+C 复制结果）不做拦截
    if (event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))
        return false;

    // 优先使用按键产生的字符（text），可正确适配键盘布局与小键盘
    const QString text = event->text();
    if (text == QLatin1String("+"))  { inputOperator(QLatin1String("+")); return true; }
    if (text == QLatin1String("-"))  { inputOperator(QLatin1String("-")); return true; }
    if (text == QLatin1String("*"))  { inputOperator(QLatin1String("*")); return true; }
    if (text == QLatin1String("/"))  { inputOperator(QLatin1String("/")); return true; }
    if (text == QLatin1String("."))  { inputDot(); return true; }
    if (text == QLatin1String(","))  { inputDot(); return true; }
    if (text == QLatin1String("="))  { equals(); return true; }
    if (text == QLatin1String("%"))  { percent(); return true; }
    if (text.length() == 1 && text.at(0).isDigit()) {
        inputDigit(text);
        return true;
    }

    // 其余按键按键码处理（兼容小键盘：小键盘按键同样产生以下键码）
    switch (event->key()) {
    case Qt::Key_0: case Qt::Key_1: case Qt::Key_2: case Qt::Key_3: case Qt::Key_4:
    case Qt::Key_5: case Qt::Key_6: case Qt::Key_7: case Qt::Key_8: case Qt::Key_9:
        inputDigit(QString::number(event->key() - Qt::Key_0));
        return true;
    case Qt::Key_Plus:
        inputOperator(QLatin1String("+"));
        return true;
    case Qt::Key_Minus:
        inputOperator(QLatin1String("-"));
        return true;
    case Qt::Key_Asterisk:
        inputOperator(QLatin1String("*"));
        return true;
    case Qt::Key_Slash:
        inputOperator(QLatin1String("/"));
        return true;
    case Qt::Key_Period:
        inputDot();
        return true;
    case Qt::Key_Equal:
        equals();
        return true;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        equals();
        return true;
    case Qt::Key_Backspace:
        backspace();
        return true;
    case Qt::Key_Delete:
    case Qt::Key_Escape:
        clearAll();
        return true;
    case Qt::Key_Percent:
        percent();
        return true;
    case Qt::Key_F9:
        // F9 键作为正负号切换快捷键
        negate();
        return true;
    default:
        return false;
    }
}

// 自动化测试入口：向计算器注入一次按键，返回当前显示文本
QString MainWindow::feedKey(int key)
{
    QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier);
    handleKeyEvent(&event);
    return displayText();
}