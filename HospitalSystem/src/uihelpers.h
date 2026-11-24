#ifndef UIHELPERS_H
#define UIHELPERS_H

#include <QString>

class QWidget;
class QApplication;

// 界面公共辅助：统一字体/样式表，以及数据库连接失败的提示对话框。
// 单独抽出，保证主程序和截图脚本使用的是同一份提示文案。
namespace UiHelpers {
void applyApplicationStyle(QApplication &app);
void showDatabaseError(QWidget *parent, const QString &dbPath, const QString &errorText);
}

#endif // UIHELPERS_H
