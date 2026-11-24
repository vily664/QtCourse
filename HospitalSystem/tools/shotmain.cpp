// 截图脚本（不属于主程序，仅用于生成实验报告的运行截图）。
// 直接复用主程序的窗口、对话框与数据访问代码，走真实的操作路径，
// 因此截图中的界面、数据与提示文案都来自程序本身。
#include <QAbstractButton>
#include <QApplication>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlRecord>
#include <QThread>
#include <QTimer>

#include <functional>

#include "common.h"
#include "databasemanager.h"
#include "logindialog.h"
#include "mainwindow.h"
#include "patientdialog.h"
#include "patientmodel.h"
#include "patientrecord.h"
#include "querypage.h"
#include "uihelpers.h"

namespace {

QString g_outDir;

void settle(int milliseconds = 160)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < milliseconds) {
        QApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(10);
    }
}

bool saveWidget(QWidget *widget, const QString &fileName, int delayMs = 220)
{
    widget->show();
    settle(delayMs);
    const QPixmap pixmap = widget->grab();
    const QString path = QDir(g_outDir).filePath(fileName);
    const bool ok = pixmap.save(path);
    qInfo().noquote() << (ok ? "截图已保存：" : "截图保存失败：") << path;
    return ok;
}

void saveModal(QWidget *widget, const QString &fileName)
{
    settle(150);
    const QString path = QDir(g_outDir).filePath(fileName);
    const bool ok = widget->grab().save(path);
    qInfo().noquote() << (ok ? "对话框截图：" : "对话框截图失败：") << path;
}

// 触发一个会弹出模态对话框的操作，并在对话框出现时执行 handler
void runModalAction(const std::function<void()> &trigger,
                    const std::function<void(QWidget *)> &handler,
                    int delayMs = 500)
{
    if (handler)
        QTimer::singleShot(delayMs, [handler]() {
            QWidget *active = QApplication::activeModalWidget();
            if (active)
                handler(active);
        });
    trigger();
    settle(140);
}

// 截取模态对话框后将其关闭（用于“提示 / 确认”类对话框）
void captureModal(const std::function<void()> &trigger, const QString &fileName)
{
    runModalAction(trigger, [fileName](QWidget *active) {
        saveModal(active, fileName);
        active->close();
    });
}

template <typename T>
T *child(QWidget *parent, const char *name)
{
    return parent->findChild<T *>(QString::fromLatin1(name));
}

void fillPatientDialog(PatientDialog *dialog, const Patient &patient)
{
    if (auto *name = child<QLineEdit>(dialog, "nameEdit"))
        name->setText(patient.name);
    if (auto *idCard = child<QLineEdit>(dialog, "idCardEdit"))
        idCard->setText(patient.idCard);
    if (auto *sex = child<QComboBox>(dialog, "sexCombo"))
        sex->setCurrentText(patient.sex);
    if (auto *dob = child<QDateEdit>(dialog, "dobEdit"))
        dob->setDate(QDate::fromString(patient.dob, QStringLiteral("yyyy-MM-dd")));
    if (auto *height = child<QDoubleSpinBox>(dialog, "heightSpin"))
        height->setValue(patient.height);
    if (auto *weight = child<QDoubleSpinBox>(dialog, "weightSpin"))
        weight->setValue(patient.weight);
    if (auto *mobile = child<QLineEdit>(dialog, "mobileEdit"))
        mobile->setText(patient.mobile);
}

// 步骤 1~18：登录 → 主界面 → 增删改查 → 各功能页 → 通用查询
bool runWindowSequence()
{
    // 1) 登录界面
    LoginDialog login;
    login.show();
    if (auto *pwd = child<QLineEdit>(&login, "passwordEdit"))
        pwd->setText(QStringLiteral("123456"));
    settle(260);
    saveWidget(&login, QStringLiteral("01_login.png"));

    // 2) 密码错误的登录提示
    if (auto *pwd = child<QLineEdit>(&login, "passwordEdit")) {
        pwd->clear();
        pwd->setText(QStringLiteral("000000"));
    }
    captureModal([&login]() { login.submitLogin(); }, QStringLiteral("02_login_error.png"));

    // 3) 正确登录（真实写入一条登录日志）
    if (auto *pwd = child<QLineEdit>(&login, "passwordEdit")) {
        pwd->clear();
        pwd->setText(QStringLiteral("123456"));
    }
    login.submitLogin();
    if (login.userId() <= 0) {
        qCritical() << "登录失败，无法继续截图流程";
        return false;
    }
    settle(200);
    login.close();

    // 4) 主窗口欢迎页
    MainWindow window(login.userId(), login.fullName(), login.userName());
    window.resize(1120, 720);
    saveWidget(&window, QStringLiteral("03_welcome.png"));

    // 5) 患者列表
    window.showPage(MainWindow::PagePatient);
    saveWidget(&window, QStringLiteral("04_patient_list.png"));

    // 6) 选中一条记录后“修改 / 删除”按钮变为可用
    window.selectPatientRow(0);
    saveWidget(&window, QStringLiteral("05_patient_selected.png"));

    // 7) 自定义代理：打开“性别”列的下拉框编辑器
    window.editCell(0, PatientModel::SexColumn);
    settle(220);
    saveWidget(&window, QStringLiteral("06_sex_delegate.png"));
    if (QWidget *editor = QApplication::focusWidget()) {
        QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
        QApplication::sendEvent(editor, &escape);
    }
    settle(200);

    // 8) 新增患者（在模态对话框中填表、截图并保存）
    Patient newPatient;
    newPatient.name = QStringLiteral("刘洋");
    newPatient.idCard = QStringLiteral("440301199807152345");
    newPatient.sex = QStringLiteral("男");
    newPatient.dob = QStringLiteral("1998-07-15");
    newPatient.height = 176.0;
    newPatient.weight = 70.0;
    newPatient.mobile = QStringLiteral("13800138009");
    newPatient.age = PatientValidator::ageFromDob(newPatient.dob);

    runModalAction([&window]() { window.onAddPatient(); },
                   [&newPatient](QWidget *active) {
                       PatientDialog *dialog = qobject_cast<PatientDialog *>(active);
                       if (!dialog)
                           return;
                       fillPatientDialog(dialog, newPatient);
                       settle(200);
                       saveModal(dialog, QStringLiteral("07_patient_add.png"));
                       dialog->save();
                   });

    // 8.1) 身份证重复：填入已存在的身份证号，由 UNIQUE 约束拦截
    Patient duplicate = newPatient;
    duplicate.name = QStringLiteral("张伟");
    duplicate.idCard = QStringLiteral("440301199003121234");
    duplicate.mobile = QStringLiteral("13800138001");
    runModalAction([&window]() { window.onAddPatient(); },
                   [&duplicate](QWidget *active) {
                       PatientDialog *dialog = qobject_cast<PatientDialog *>(active);
                       if (!dialog)
                           return;
                       fillPatientDialog(dialog, duplicate);
                       QTimer::singleShot(600, []() {
                           QWidget *box = QApplication::activeModalWidget();
                           if (!box)
                               return;
                           saveModal(box, QStringLiteral("20_duplicate_idcard.png"));
                           box->close();
                       });
                       dialog->save();
                   });
    settle(150);

    // 9) 必填字段为空时的校验提示（姓名留空）
    runModalAction([&window]() { window.onAddPatient(); },
                   [](QWidget *active) {
                       PatientDialog *dialog = qobject_cast<PatientDialog *>(active);
                       if (!dialog)
                           return;
                       QTimer::singleShot(400, []() {
                           QWidget *box = QApplication::activeModalWidget();
                           if (!box)
                               return;
                           saveModal(box, QStringLiteral("08_validate_error.png"));
                           box->close();
                       });
                       dialog->save();
                       dialog->reject();
                   });
    settle(150);

    // 10) 修改患者信息（选中第 1 行后打开编辑对话框，并把体重改为 72）
    window.showPage(MainWindow::PagePatient);
    window.selectPatientRow(0);
    runModalAction([&window]() { window.onEditPatient(); },
                   [](QWidget *active) {
                       PatientDialog *dialog = qobject_cast<PatientDialog *>(active);
                       if (!dialog)
                           return;
                       settle(200);
                       if (auto *weight = child<QDoubleSpinBox>(dialog, "weightSpin"))
                           weight->setValue(72.0);
                       settle(80);
                       saveModal(dialog, QStringLiteral("09_patient_edit.png"));
                       dialog->save();
                   });
    settle(220);

    // 11) 修改提交后回到列表，确认表格已刷新为 72.0
    window.showPage(MainWindow::PagePatient);
    window.selectPatientRow(0);
    saveWidget(&window, QStringLiteral("18_patient_after_edit.png"));

    // 12) 删除确认（选择“否”，数据保持不变）
    window.selectPatientRow(1);
    captureModal([&window]() { window.onDeletePatient(); },
                 QStringLiteral("10_delete_confirm.png"));

    // 12) 真正删除最后一条记录（确认框选择“是”）
    window.selectPatientRow(window.patientRowCount() - 1);
    runModalAction([&window]() { window.onDeletePatient(); },
                   [](QWidget *active) {
                       QMessageBox *box = qobject_cast<QMessageBox *>(active);
                       if (box && box->button(QMessageBox::Yes))
                           box->button(QMessageBox::Yes)->click();
                   });
    settle(220);

    // 13) 删除提交后回到列表，确认记录已移除、总数回到 8 条
    window.showPage(MainWindow::PagePatient);
    saveWidget(&window, QStringLiteral("19_patient_after_delete.png"));

    // 14) 查询无结果时的界面状态
    window.showPage(MainWindow::PagePatient);
    window.setSearchKeyword(QStringLiteral("zzzz"));
    window.onSearchPatients();
    saveWidget(&window, QStringLiteral("11_query_empty.png"));
    window.onResetSearch();

    // 14) 医生管理
    window.showPage(MainWindow::PageDoctor);
    saveWidget(&window, QStringLiteral("12_doctor.png"));

    // 15) 科室管理
    window.showPage(MainWindow::PageDepartment);
    saveWidget(&window, QStringLiteral("13_department.png"));

    // 16) 操作记录
    window.showPage(MainWindow::PageHistory);
    saveWidget(&window, QStringLiteral("14_history.png"));

    // 17) 通用查询：各科室医生人数
    window.runDemoQuery(QStringLiteral(
        "SELECT dp.NAME AS 科室, COUNT(d.ID) AS 医生人数 FROM Department dp "
        "LEFT JOIN Doctor d ON d.DEPARTMENT_ID = dp.ID "
        "GROUP BY dp.ID, dp.NAME ORDER BY 医生人数 DESC"));
    saveWidget(&window, QStringLiteral("15_query_result.png"));

    // 18) 通用查询：查看 Patient 表结构
    window.runDemoQuery(QStringLiteral("PRAGMA table_info(Patient)"));
    saveWidget(&window, QStringLiteral("16_table_schema.png"));

    return true;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    UiHelpers::applyApplicationStyle(app);

    g_outDir = (argc > 1) ? QString::fromLocal8Bit(argv[1])
                          : QDir::tempPath() + QStringLiteral("/lab3_shots");
    QDir().mkpath(g_outDir);

    const QString demoDb = QDir(g_outDir).filePath(QStringLiteral("hospital_demo.db"));
    QFile::remove(demoDb);
    if (!DatabaseManager::instance().open(demoDb)) {
        qCritical().noquote() << "演示数据库打开失败：" << DatabaseManager::instance().lastError();
        return 1;
    }

    if (!runWindowSequence())
        return 1;

    // 19) 数据库连接失败提示（用损坏的数据库文件模拟真实故障）
    const QString brokenDb = QDir(g_outDir).filePath(QStringLiteral("broken.db"));
    QFile broken(brokenDb);
    if (broken.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        broken.write("this is not a sqlite database");
        broken.close();
    }
    DatabaseManager::instance().close();
    const bool opened = DatabaseManager::instance().open(brokenDb);
    const QString error = opened ? QString() : DatabaseManager::instance().lastError();
    qInfo().noquote() << "模拟数据库连接失败，错误信息：" << error;
    captureModal([brokenDb, error]() {
        UiHelpers::showDatabaseError(nullptr, brokenDb, error);
    }, QStringLiteral("17_db_error.png"));
    if (opened)
        DatabaseManager::instance().close();

    qInfo() << "截图脚本执行完成";
    return 0;
}
