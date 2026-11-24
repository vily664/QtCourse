#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSqlRecord>

class QAction;
class QLabel;
class QLineEdit;
class QPushButton;
class QSqlQueryModel;
class QStackedWidget;
class QTableView;
class QToolBar;

class PatientModel;
class SexDelegate;
class QueryPage;

// 主窗口：QStackedWidget 承载 欢迎 / 患者 / 医生 / 科室 / 操作记录 / 通用查询 六个页面，
// 工具栏与按钮由代码创建，数据访问统一交给 Model 层与 DatabaseManager。
class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    enum Page {
        PageWelcome = 0,
        PagePatient,
        PageDoctor,
        PageDepartment,
        PageHistory,
        PageQuery
    };

    explicit MainWindow(int userId, const QString &fullName, const QString &username,
                        QWidget *parent = nullptr);
    ~MainWindow() override;

    // 导航与查询的公开接口（界面内部与截图脚本共用同一套逻辑）
    void showPage(int page);
    void applyPatientQuery(const QString &keyword);
    void setSearchKeyword(const QString &keyword);
    int patientRowCount() const;
    QSqlRecord patientRecordAt(int row) const;
    bool selectPatientRow(int row);
    bool editCell(int row, int column);
    void runDemoQuery(const QString &sql);

public slots:
    void onSearchPatients();
    void onResetSearch();
    void onAddPatient();
    void onEditPatient();
    void onDeletePatient();
    void onPatientSelectionChanged();
    void onInlinePatientEdit();
    void onAddDoctor();
    void onDeleteDoctor();
    void onAddDepartment();
    void onDeleteDepartment();
    void refreshDoctorTable();
    void refreshDepartmentTable();
    void refreshHistoryTable();

private:
    void buildUi();
    void buildToolBar();
    QWidget *createWelcomePage();
    QWidget *createPatientPage();
    QWidget *createDoctorPage();
    QWidget *createDepartmentPage();
    QWidget *createHistoryPage();

    void updatePatientPageState();
    void logEvent(const QString &event, int userId = 0);
    int currentPatientRow() const;
    static QString pageName(int page);

    QStackedWidget *m_stack = nullptr;
    QToolBar *m_toolBar = nullptr;
    QLabel *m_userLabel = nullptr;

    QAction *m_actHome = nullptr;
    QAction *m_actPatient = nullptr;
    QAction *m_actDoctor = nullptr;
    QAction *m_actDepartment = nullptr;
    QAction *m_actHistory = nullptr;
    QAction *m_actQuery = nullptr;

    QLineEdit *m_searchEdit = nullptr;
    QLabel *m_emptyTip = nullptr;
    QTableView *m_patientView = nullptr;
    QPushButton *m_btnEditPatient = nullptr;
    QPushButton *m_btnDeletePatient = nullptr;
    PatientModel *m_patientModel = nullptr;
    SexDelegate *m_sexDelegate = nullptr;
    QString m_lastKeyword;

    QTableView *m_doctorView = nullptr;
    QSqlQueryModel *m_doctorModel = nullptr;
    QLabel *m_doctorTip = nullptr;

    QTableView *m_departmentView = nullptr;
    QSqlQueryModel *m_departmentModel = nullptr;
    QLabel *m_departmentTip = nullptr;

    QTableView *m_historyView = nullptr;
    QSqlQueryModel *m_historyModel = nullptr;
    QLabel *m_historyTip = nullptr;

    QueryPage *m_queryPage = nullptr;

    int m_userId = 0;
    QString m_fullName;
    QString m_username;
};

#endif // MAINWINDOW_H
