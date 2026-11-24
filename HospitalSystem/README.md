# 医院诊疗信息管理系统（Qt SQL + Model/View 实验3）

Qt 5.12.11 + MinGW 7.3 64bit 工程，使用 QSQLITE 数据库，界面全部由代码构建（无 .ui 文件）。

## 目录结构

	HospitalSystem.pro        主工程文件
	src/                      全部源码（mainwindow / patientmodel / sexdelegate / querypage 等）
	tools/                    截图脚本（不属于作业要求，仅用于生成报告截图）
	db/hospital.sql           SQLite 建表脚本，供 Navicat 或命令行执行
	screenshots/              运行截图

## 数据库

默认数据库文件是 exe 同级的 hospital.db，首次运行自动建表并写入演示数据（5 科室、5 医生、8 患者、2 个账号）。
也可以用命令行参数指定数据库文件，便于演示和测试：

	HospitalSystem.exe --db D:/tmp/test.db

建表语句见 db/hospital.sql，与程序内 DatabaseManager::createTables() 完全一致。

## 登录账号

	admin / 123456          管理员
	chenjiaru / 123456      陈嘉茹

## 构建

	qmake HospitalSystem.pro -spec win32-g++
	mingw32-make -j4

产物在 build/debug/HospitalSystem.exe。数据库连接失败时程序会弹出错误框并退出。

## 功能对照实验要求

1. LoginDialog 校验 User 表：用户不存在、密码错误分别提示；支持注册新账号。
2. 主窗口 QStackedWidget 切换首页 / 患者管理 / 医生管理 / 科室管理 / 操作记录 / 通用查询六个页面，QToolBar 中 6 个 checkable QAction 由代码创建。
3. 患者列表用 QSqlTableModel 派生类 PatientModel（OnManualSubmit），查找用 setFilter + LIKE，添加 / 修改走对话框 + submitAll，失败 revertAll 并给出中文提示。
4. SexDelegate 继承 QStyledItemDelegate，为"性别"列提供 QComboBox 编辑器，选完即 commitData 提交。
5. 医生、科室管理用 QSqlQueryModel + 关联查询，展示"科室名称"而非外键 ID。
6. QueryPage 用 QSqlQuery 执行用户输入的 SQL，再用 QSqlQueryModel 显示，只允许 SELECT / PRAGMA / WITH 语句。
7. 登录、退出、患者增删改都写 History 表，操作记录页可查询。
