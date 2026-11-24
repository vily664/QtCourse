#include "uihelpers.h"

#include <QApplication>
#include <QFont>
#include <QLibraryInfo>
#include <QMessageBox>
#include <QTranslator>

namespace {

const char *kStyleSheet = R"(
QWidget {
    font-family: "Microsoft YaHei", "微软雅黑", sans-serif;
    font-size: 10.5pt;
    color: #1F2937;
}
QMainWindow, QDialog { background: #F5F7FA; }
QPushButton {
    background: #FFFFFF;
    border: 1px solid #D0D7DE;
    border-radius: 6px;
    padding: 5px 16px;
    min-height: 22px;
}
QPushButton:hover  { background: #EAF2FF; border-color: #2F6FED; }
QPushButton:pressed{ background: #DBEAFE; }
QPushButton:disabled { color: #9CA3AF; border-color: #E5E7EB; background: #F9FAFB; }
QPushButton#primaryButton {
    background: #2F6FED; border: 1px solid #2F6FED; color: #FFFFFF; font-weight: 600;
}
QPushButton#primaryButton:hover   { background: #2560D6; }
QPushButton#primaryButton:pressed { background: #1E4FBF; }
QPushButton#cardButton {
    background: #FFFFFF; border: 1px solid #D0D7DE; border-radius: 10px;
    font-size: 13pt; font-weight: 600; min-height: 84px; padding: 0px;
}
QPushButton#cardButton:hover { border-color: #2F6FED; color: #2F6FED; background: #F5F9FF; }
QLineEdit, QComboBox, QDateEdit, QDoubleSpinBox, QPlainTextEdit, QSpinBox {
    background: #FFFFFF; border: 1px solid #D0D7DE; border-radius: 4px;
    padding: 3px 6px; min-height: 22px;
    selection-background-color: #DBEAFE; selection-color: #1E3A8A;
}
QLineEdit:focus, QComboBox:focus, QDateEdit:focus, QDoubleSpinBox:focus, QPlainTextEdit:focus {
    border-color: #2F6FED;
}
QTableView {
    background: #FFFFFF;
    border: 1px solid #E5E7EB;
    border-radius: 6px;
    gridline-color: #EEF2F7;
    alternate-background-color: #F8FAFC;
    selection-background-color: #DBEAFE;
    selection-color: #1E3A8A;
}
QHeaderView::section {
    background: #F1F5F9; padding: 6px; border: 0;
    border-right: 1px solid #E5E7EB; border-bottom: 1px solid #E5E7EB;
    font-weight: 600;
}
QToolBar { background: #FFFFFF; border-bottom: 1px solid #E5E7EB; spacing: 4px; padding: 5px; }
QToolBar QToolButton { padding: 5px 12px; border-radius: 5px; }
QToolBar QToolButton:hover { background: #EAF2FF; }
QToolBar QToolButton:checked { background: #DBEAFE; color: #1E4FBF; font-weight: 600; }
QStatusBar { background: #FFFFFF; border-top: 1px solid #E5E7EB; color: #4B5563; }
QLabel#pageTitle   { font-size: 16pt; font-weight: 700; color: #1E3A8A; }
QLabel#pageSubTitle{ color: #6B7280; }
QLabel#emptyTip    { color: #B45309; background: #FFFBEB; border: 1px solid #FDE68A;
                     border-radius: 6px; padding: 8px 12px; }
QLabel#hintLabel   { color: #6B7280; }
)";

} // namespace

void UiHelpers::applyApplicationStyle(QApplication &app)
{
    QFont font(QStringLiteral("Microsoft YaHei"));
    font.setPointSize(10);
    app.setFont(font);
    app.setStyleSheet(QString::fromUtf8(kStyleSheet));

    // 加载 Qt 自带的中文翻译，使 QMessageBox 的标准按钮显示为“是 / 否 / 确定”
    static QTranslator *translator = nullptr;
    if (!translator) {
        translator = new QTranslator(&app);
        const QString dir = QLibraryInfo::location(QLibraryInfo::TranslationsPath);
        if (translator->load(QStringLiteral("qtbase_zh_CN"), dir)
            || translator->load(QStringLiteral("qt_zh_CN"), dir)) {
            app.installTranslator(translator);
        }
    }
}

void UiHelpers::showDatabaseError(QWidget *parent, const QString &dbPath, const QString &errorText)
{
    QMessageBox box(parent);
    box.setIcon(QMessageBox::Critical);
    box.setWindowTitle(QStringLiteral("数据库连接失败"));
    box.setText(QStringLiteral("无法连接数据库，程序不能继续运行。"));
    box.setInformativeText(QStringLiteral("数据库文件：%1\n错误信息：%2").arg(dbPath, errorText));
    box.setDetailedText(QStringLiteral("排查建议：\n"
                                       "1. 检查数据库文件所在目录是否存在、是否具有写权限；\n"
                                       "2. 检查数据库文件是否被其他程序（如 Navicat）独占；\n"
                                       "3. 若数据库文件损坏，可删除后由程序自动重建。"));
    box.setStandardButtons(QMessageBox::Close);
    box.exec();
}
