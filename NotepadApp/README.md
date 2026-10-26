# 简单文本编辑器（Qt 实验二）

东莞理工学院《Qt 应用程序开发》课程实验二：基于 Qt 5.12.11 的多窗口简单文本编辑器。

## 功能

- **文件**：新建 / 打开 / 保存 / 另存为，关闭未保存文件时提示
- **编辑**：撤销 / 重做 / 剪切 / 复制 / 粘贴 / 全选，Action 使能状态与编辑状态联动
- **查找 / 替换**：独立对话框，支持区分大小写、全词匹配、向上/向下查找、单个替换与全部替换
- **格式**：字体、字体颜色、背景颜色设置，自动换行开关
- **视图**：工具栏 / 状态栏显示隐藏，行号显示 / 隐藏
- **状态栏**：实时显示光标行列、字符数与行数
- **标题**：根据文件修改状态自动添加"*"标记
- **多窗口**：主窗口 + 查找对话框 + 替换对话框 + 关于对话框
- **自定义控件**：从 QPlainTextEdit 派生 CodeEditor，通过 UI 设计器 promote 实现行号显示
- **定时自动保存**（选做）：每 60 秒自动保存已命名文件

## 构建运行

环境：Qt 5.12.11（MinGW 7.3.0 64-bit）

方式一（Qt Creator）：
1. 打开 `NotepadApp.pro`
2. 选择 `Desktop Qt 5.12.11 MinGW 64-bit` 套件
3. 构建并运行

方式二（命令行）：
```bat
set PATH=D:\Qt\5.12.11\mingw73_64\bin;D:\Qt\Tools\mingw730_64\bin;%PATH%
cd build
qmake ..\NotepadApp.pro
mingw32-make -j8
release\NotepadApp.exe
```

## 目录结构

```
NotepadApp/
├── NotepadApp.pro          # 工程文件
├── main.cpp                # 程序入口
├── mainwindow.h/.cpp/.ui   # 主窗口（UI 设计器 + Action 编辑器）
├── codeeditor.h/.cpp       # 可显示行号的自定义编辑器（promote）
├── finddialog.h/.cpp/.ui   # 查找对话框
├── replacedialog.h/.cpp/.ui# 替换对话框
├── res.qrc                 # 资源文件（工具栏图标）
└── icons/                  # SVG 图标
```

## 参考资料

- Qt 官方 Code Editor 示例：https://doc.qt.io/qt-5/qtwidgets-widgets-codeeditor-example.html
