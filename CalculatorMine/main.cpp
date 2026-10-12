#include "mainwindow.h"
#include <QApplication>
#include <QFile>
#include <QPixmap>
#include <QTextStream>
#include <initializer_list>
#include <QStringList>

// ---------------------------------------------------------------------------
// 自动化自测模式（--selftest）
// 直接向核心逻辑注入按键序列并记录 显示区/表达式区 状态，
// 用于验证：四则运算、小数、连续小数点、连续操作符、连续运算、
// 除零、计算后继续输入、退格、清除、正负号切换、百分号等边界情况。
// 结果写入 selftest_result.txt（GUI 程序无控制台，故直接输出到文件）。
// ---------------------------------------------------------------------------
static QList<QString> g_lines;

static void runStep(MainWindow &w, const char *name, std::initializer_list<int> keys)
{
    for (int key : keys)
        w.feedKey(key);

    // 说明：不使用 QString::asprintf 拼接（Windows 下 %s 会按系统码页转换导致乱码），
    // 改为 QString 直接拼接，保证日志为 UTF-8 输出。
    QString line = QString::fromUtf8(name);
    while (line.toUtf8().size() < 32)
        line += QLatin1Char(' ');
    g_lines.append(line + QStringLiteral(" 显示=[") + w.displayText()
                   + QStringLiteral("]  表达式=[") + w.expressionText() + QLatin1Char(']'));
}

static int runSelfTest()
{
    MainWindow w;

    g_lines.append(QStringLiteral("===== 计算器自动化自测结果 ====="));
    g_lines.append(QString());

    runStep(w, "基本加法 12+34=", {Qt::Key_1, Qt::Key_2, Qt::Key_Plus, Qt::Key_3, Qt::Key_4, Qt::Key_Equal});
    runStep(w, "小数减法 1.5-2.75=", {Qt::Key_1, Qt::Key_Period, Qt::Key_5, Qt::Key_Minus,
                                      Qt::Key_2, Qt::Key_Period, Qt::Key_7, Qt::Key_5, Qt::Key_Equal});
    runStep(w, "乘法 6*7=", {Qt::Key_6, Qt::Key_Asterisk, Qt::Key_7, Qt::Key_Equal});
    runStep(w, "除法 9/4=", {Qt::Key_9, Qt::Key_Slash, Qt::Key_4, Qt::Key_Equal});

    w.feedKey(Qt::Key_Delete);  // 清除（等价于按 C 键）
    runStep(w, "连续小数点 1.2.3", {Qt::Key_1, Qt::Key_Period, Qt::Key_2, Qt::Key_Period, Qt::Key_3});
    runStep(w, "先按点再输 .5", {Qt::Key_Delete, Qt::Key_Period, Qt::Key_5});
    runStep(w, "前导零 007", {Qt::Key_Delete, Qt::Key_0, Qt::Key_0, Qt::Key_7});

    w.feedKey(Qt::Key_Delete);  // 清除（等价于按 C 键）
    runStep(w, "连续操作符 5+-3=", {Qt::Key_5, Qt::Key_Plus, Qt::Key_Minus, Qt::Key_3, Qt::Key_Equal});
    runStep(w, "连续运算 5+3+2=", {Qt::Key_5, Qt::Key_Plus, Qt::Key_3, Qt::Key_Plus, Qt::Key_2, Qt::Key_Equal});

    w.feedKey(Qt::Key_Delete);  // 清除（等价于按 C 键）
    runStep(w, "除零 8/0=", {Qt::Key_8, Qt::Key_Slash, Qt::Key_0, Qt::Key_Equal});
    runStep(w, "除零后输入 5", {Qt::Key_5});

    w.feedKey(Qt::Key_Delete);  // 清除（等价于按 C 键）
    runStep(w, "计算后继续 5+3= 再*2=", {Qt::Key_5, Qt::Key_Plus, Qt::Key_3, Qt::Key_Equal,
                                         Qt::Key_Asterisk, Qt::Key_2, Qt::Key_Equal});
    runStep(w, "计算后新输入 7", {Qt::Key_7});

    w.feedKey(Qt::Key_Delete);  // 清除（等价于按 C 键）
    runStep(w, "退格 123退格", {Qt::Key_1, Qt::Key_2, Qt::Key_3, Qt::Key_Backspace});
    runStep(w, "操作符后退格 5+退格", {Qt::Key_Delete, Qt::Key_5, Qt::Key_Plus, Qt::Key_Backspace});

    w.feedKey(Qt::Key_Delete);  // 清除（等价于按 C 键）
    runStep(w, "清除 C(Delete)", {Qt::Key_5, Qt::Key_Plus, Qt::Key_3, Qt::Key_Delete});
    runStep(w, "操作符后直接= 5+=", {Qt::Key_5, Qt::Key_Plus, Qt::Key_Equal});

    // ---- 单操作数操作符测试 ----
    w.feedKey(Qt::Key_Delete);  // 清除
    runStep(w, "正负号切换 5±", {Qt::Key_5, Qt::Key_F9});
    runStep(w, "正负号再切回 -5±", {Qt::Key_F9});
    runStep(w, "百分号 50%", {Qt::Key_Delete, Qt::Key_5, Qt::Key_0, Qt::Key_Percent});
    runStep(w, "百分号 0%", {Qt::Key_Delete, Qt::Key_0, Qt::Key_Percent});
    runStep(w, "小数百分号 2.5%", {Qt::Key_Delete, Qt::Key_2, Qt::Key_Period, Qt::Key_5, Qt::Key_Percent});
    runStep(w, "计算后± 2+3= 再±", {Qt::Key_Delete, Qt::Key_2, Qt::Key_Plus, Qt::Key_3, Qt::Key_Equal, Qt::Key_F9});

    g_lines.append(QString());
    g_lines.append(QStringLiteral("===== 自测完成 ====="));

    // 写入结果文件
    QFile out(QStringLiteral("selftest_result.txt"));
    if (out.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream ts(&out);
        ts.setCodec("UTF-8");
        for (const QString &line : g_lines)
            ts << line << '\n';
    }
    return 0;
}

// ---------------------------------------------------------------------------
// 截图模式（--screenshot <场景> <输出文件>）
// 把指定场景的真实界面状态渲染为 PNG，用于实验报告运行结果截图。
// ---------------------------------------------------------------------------
static void feedAll(MainWindow &w, std::initializer_list<int> keys)
{
    for (int key : keys)
        w.feedKey(key);
}

static int runScreenshot(const QString &scenario, const QString &outFile)
{
    MainWindow w;
    w.show();
    QApplication::processEvents();

    if (scenario == QLatin1String("ui")) {
        // 初始界面
    } else if (scenario == QLatin1String("basic")) {
        feedAll(w, {Qt::Key_1, Qt::Key_2, Qt::Key_Plus, Qt::Key_3, Qt::Key_4, Qt::Key_Equal});
    } else if (scenario == QLatin1String("decimal")) {
        feedAll(w, {Qt::Key_1, Qt::Key_2, Qt::Key_Period, Qt::Key_5, Qt::Key_Plus,
                    Qt::Key_3, Qt::Key_Period, Qt::Key_7, Qt::Key_5, Qt::Key_Equal});
    } else if (scenario == QLatin1String("multiply")) {
        feedAll(w, {Qt::Key_6, Qt::Key_Asterisk, Qt::Key_7, Qt::Key_Equal});
    } else if (scenario == QLatin1String("continuous")) {
        feedAll(w, {Qt::Key_5, Qt::Key_Plus, Qt::Key_3, Qt::Key_Plus, Qt::Key_2, Qt::Key_Equal});
    } else if (scenario == QLatin1String("divide0")) {
        feedAll(w, {Qt::Key_8, Qt::Key_Slash, Qt::Key_0, Qt::Key_Equal});
    } else if (scenario == QLatin1String("dot")) {
        feedAll(w, {Qt::Key_1, Qt::Key_Period, Qt::Key_2, Qt::Key_Period, Qt::Key_3});
    } else if (scenario == QLatin1String("backspace")) {
        feedAll(w, {Qt::Key_1, Qt::Key_2, Qt::Key_3, Qt::Key_Backspace});
    } else if (scenario == QLatin1String("keyboard")) {
        feedAll(w, {Qt::Key_7, Qt::Key_8, Qt::Key_9, Qt::Key_Asterisk, Qt::Key_5, Qt::Key_Equal});
    } else if (scenario == QLatin1String("clear")) {
        feedAll(w, {Qt::Key_5, Qt::Key_Plus, Qt::Key_3, Qt::Key_Delete});
    } else if (scenario == QLatin1String("negate")) {
        feedAll(w, {Qt::Key_5, Qt::Key_F9});
    } else if (scenario == QLatin1String("percent")) {
        feedAll(w, {Qt::Key_5, Qt::Key_0, Qt::Key_Percent});
    } else {
        return 2;
    }

    QApplication::processEvents();
    QPixmap pm = w.grab();
    if (!pm.save(outFile, "PNG"))
        return 3;
    return 0;
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Calculator"));

    // 自测模式：创建窗口但不进入事件循环，结果写入 selftest_result.txt
    // 截图模式：--screenshot <场景> <输出文件>，渲染真实界面状态为 PNG
    const QStringList args = QCoreApplication::arguments();
    if (args.contains(QLatin1String("--selftest")))
        return runSelfTest();
    const int idx = args.indexOf(QLatin1String("--screenshot"));
    if (idx >= 0 && idx + 2 < args.size())
        return runScreenshot(args.at(idx + 1), args.at(idx + 2));

    MainWindow w;
    w.show();

    return app.exec();
}