#ifndef COMMON_H
#define COMMON_H

#include <QString>

// 全局常量：程序标题与开发者信息（实验要求界面中必须出现学号与姓名）
namespace AppInfo {
inline QString appTitle()      { return QStringLiteral("医院诊疗信息管理系统"); }
inline QString developerName() { return QStringLiteral("陈嘉茹"); }
inline QString developerId()   { return QStringLiteral("2024414300201"); }
inline QString developerClass(){ return QStringLiteral("软卓2班"); }
inline QString schoolName()    { return QStringLiteral("东莞理工学院计算机科学与技术学院"); }
inline QString developerInfo() { return QStringLiteral("开发者：%1　学号：%2").arg(developerName(), developerId()); }
}

#endif // COMMON_H
