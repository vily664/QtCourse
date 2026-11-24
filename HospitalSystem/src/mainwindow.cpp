#include "mainwindow.h"

#include <QAction>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTableView>
#include <QTimer>
#include <QToolBar>
#include <QVBoxLayout>

#include "common.h"
#include "databasemanager.h"
#include "departmentdialog.h"
#include "doctordialog.h"
#include "patientdialog.h"
#include "patientmodel.h"
#include "querypage.h"
#include "sexdelegate.h"

namespace {

QVariant recordValue(const QSqlRecord &record, const QString &fieldName)
{
    const int index = record.indexOf(fieldName);
    return index >= 0 ? record.value(index) : QVariant();
}

Patient patientFromRecord(const QSqlRecord &record)
{
    Patient patient;
    patient.id = recordValue(record, QStringLiteral("ID")).toInt();
    patient.idCard = recordValue(record, QStringLiteral("ID_CARD")).toString();
    patient.name = recordValue(record, QStringLiteral("NAME")).toString();
    patient.sex = recordValue(record, QStringLiteral("SEX")).toString();
    patient.dob = recordValue(record, QStringLiteral("DOB")).toString();
    patient.height = recordValue(record, QStringLiteral("HEIGHT")).toDouble();
    patient.weight = recordValue(record, QStringLiteral("WEIGHT")).toDouble();
    patient.mobile = recordValue(record, QStringLiteral("MOBILEPHONE")).toString();
    patient.age = recordValue(record, QStringLiteral("AGE")).toInt();
    return patient;
}

QPushButton *createCardButton(const QString &text, QWidget *parent)
{
    QPushButton *button = new QPushButton(text, parent);
    button->setObjectName(QStringLiteral("cardButton"));
    button->setMinimumSize(200, 96);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

void configureReadOnlyView(QTableView *view)
{
    view->setAlternatingRowColors(true);
    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    view->setSelectionMode(QAbstractItemView::SingleSelection);
    view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    view->verticalHeader()->setVisible(false);
    view->horizontalHeader()->setStretchLastSection(false);
}

} // namespace

MainWindow::MainWindow(int userId, const QString &fullName, const QString &username,
                       QWidget *parent)
    : QMainWindow(parent)
    , m_userId(userId)
    , m_fullName(fullName)
    , m_username(username)
{
    buildUi();
    buildToolBar();
    resize(1080, 700);
    setMinimumSize(960, 640);
    showPage(PageWelcome);
}

MainWindow::~MainWindow() = default;

void MainWindow::buildUi()
{
    m_stack = new QStackedWidget(this);
    m_stack->addWidget(createWelcomePage());
    m_stack->addWidget(createPatientPage());
    m_stack->addWidget(createDoctorPage());
    m_stack->addWidget(createDepartmentPage());
    m_stack->addWidget(createHistoryPage());

    m_queryPage = new QueryPage(this);
    m_stack->addWidget(m_queryPage);
    setCentralWidget(m_stack);

    QLabel *devLabel = new QLabel(
        QStringLiteral("%1　%2　Qt %3")
            .arg(AppInfo::developerInfo(), AppInfo::developerClass(),
                 QString::fromLatin1(qVersion())),
        this);
    devLabel->setObjectName(QStringLiteral("hintLabel"));
    statusBar()->addPermanentWidget(devLabel);
    statusBar()->setSizeGripEnabled(false);
    statusBar()->showMessage(QStringLiteral("就绪"));
}

void MainWindow::buildToolBar()
{
    m_toolBar = addToolBar(QStringLiteral("功能导航"));
    m_toolBar->setObjectName(QStringLiteral("navToolBar"));
    m_toolBar->setMovable(false);
    m_toolBar->setToolButtonStyle(Qt::ToolButtonTextOnly);

    m_actHome = m_toolBar->addAction(QStringLiteral("首页"));
    m_actPatient = m_toolBar->addAction(QStringLiteral("患者管理"));
    m_actDoctor = m_toolBar->addAction(QStringLiteral("医生管理"));
    m_actDepartment = m_toolBar->addAction(QStringLiteral("科室管理"));
    m_actHistory = m_toolBar->addAction(QStringLiteral("操作记录"));
    m_actQuery = m_toolBar->addAction(QStringLiteral("通用查询"));

    m_actHome->setCheckable(true);
    m_actPatient->setCheckable(true);
    m_actDoctor->setCheckable(true);
    m_actDepartment->setCheckable(true);
    m_actHistory->setCheckable(true);
    m_actQuery->setCheckable(true);

    connect(m_actHome, &QAction::triggered, this, [this]() { showPage(PageWelcome); });
    connect(m_actPatient, &QAction::triggered, this, [this]() { showPage(PagePatient); });
    connect(m_actDoctor, &QAction::triggered, this, [this]() { showPage(PageDoctor); });
    connect(m_actDepartment, &QAction::triggered, this, [this]() { showPage(PageDepartment); });
    connect(m_actHistory, &QAction::triggered, this, [this]() { showPage(PageHistory); });
    connect(m_actQuery, &QAction::triggered, this, [this]() { showPage(PageQuery); });

    m_toolBar->addSeparator();
    QWidget *spacer = new QWidget(this);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_toolBar->addWidget(spacer);

    m_userLabel = new QLabel(QStringLiteral("当前操作员：%1（%2）").arg(m_fullName, m_username), this);
    m_userLabel->setObjectName(QStringLiteral("hintLabel"));
    m_toolBar->addWidget(m_userLabel);
}

QWidget *MainWindow::createWelcomePage()
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *root = new QVBoxLayout(page);
    root->setContentsMargins(40, 34, 40, 22);
    root->setSpacing(12);

    QLabel *title = new QLabel(QStringLiteral("欢迎使用") + AppInfo::appTitle(), page);
    title->setObjectName(QStringLiteral("pageTitle"));
    root->addWidget(title);

    QLabel *subTitle = new QLabel(
        QStringLiteral("请选择要进入的功能模块，所有数据保存在 SQLite 数据库 hospital.db 中。"), page);
    subTitle->setObjectName(QStringLiteral("pageSubTitle"));
    root->addWidget(subTitle);
    root->addSpacing(6);

    QGridLayout *grid = new QGridLayout;
    grid->setHorizontalSpacing(18);
    grid->setVerticalSpacing(18);

    QPushButton *patientButton = createCardButton(QStringLiteral("患者管理"), page);
    QPushButton *doctorButton = createCardButton(QStringLiteral("医生管理"), page);
    QPushButton *departmentButton = createCardButton(QStringLiteral("科室管理"), page);
    QPushButton *historyButton = createCardButton(QStringLiteral("操作记录"), page);
    QPushButton *queryButton = createCardButton(QStringLiteral("通用查询"), page);

    grid->addWidget(patientButton, 0, 0);
    grid->addWidget(doctorButton, 0, 1);
    grid->addWidget(departmentButton, 0, 2);
    grid->addWidget(historyButton, 1, 0);
    grid->addWidget(queryButton, 1, 1);

    connect(patientButton, &QPushButton::clicked, this, [this]() { showPage(PagePatient); });
    connect(doctorButton, &QPushButton::clicked, this, [this]() { showPage(PageDoctor); });
    connect(departmentButton, &QPushButton::clicked, this, [this]() { showPage(PageDepartment); });
    connect(historyButton, &QPushButton::clicked, this, [this]() { showPage(PageHistory); });
    connect(queryButton, &QPushButton::clicked, this, [this]() { showPage(PageQuery); });

    root->addStretch(1);
    root->addLayout(grid);
    root->addStretch(2);

    QLabel *footer = new QLabel(
        QStringLiteral("%1　%2　班级：%3")
            .arg(AppInfo::schoolName(), AppInfo::developerInfo(), AppInfo::developerClass()), page);
    footer->setObjectName(QStringLiteral("hintLabel"));
    root->addWidget(footer);

    return page;
}

QWidget *MainWindow::createPatientPage()
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *root = new QVBoxLayout(page);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(8);

    QLabel *title = new QLabel(QStringLiteral("患者管理"), page);
    title->setObjectName(QStringLiteral("pageTitle"));
    root->addWidget(title);

    QLabel *subTitle = new QLabel(
        QStringLiteral("可按姓名 / 身份证号 / 手机号查询；双击“性别”单元格可用下拉框直接修改。"), page);
    subTitle->setObjectName(QStringLiteral("pageSubTitle"));
    root->addWidget(subTitle);

    QHBoxLayout *bar = new QHBoxLayout;
    bar->setSpacing(8);
    QLabel *keywordLabel = new QLabel(QStringLiteral("查询关键字："), page);
    m_searchEdit = new QLineEdit(page);
    m_searchEdit->setObjectName(QStringLiteral("searchEdit"));
    m_searchEdit->setPlaceholderText(QStringLiteral("姓名 / 身份证号 / 手机号"));
    m_searchEdit->setFixedWidth(260);
    m_searchEdit->setClearButtonEnabled(true);

    QPushButton *searchButton = new QPushButton(QStringLiteral("查找"), page);
    searchButton->setObjectName(QStringLiteral("primaryButton"));
    QPushButton *resetButton = new QPushButton(QStringLiteral("重置"), page);
    resetButton->setObjectName(QStringLiteral("resetButton"));
    QPushButton *addButton = new QPushButton(QStringLiteral("添加"), page);
    addButton->setObjectName(QStringLiteral("addButton"));
    m_btnEditPatient = new QPushButton(QStringLiteral("修改"), page);
    m_btnEditPatient->setObjectName(QStringLiteral("editButton"));
    m_btnDeletePatient = new QPushButton(QStringLiteral("删除"), page);
    m_btnDeletePatient->setObjectName(QStringLiteral("deleteButton"));

    bar->addWidget(keywordLabel);
    bar->addWidget(m_searchEdit);
    bar->addWidget(searchButton);
    bar->addWidget(resetButton);
    bar->addStretch();
    bar->addWidget(addButton);
    bar->addWidget(m_btnEditPatient);
    bar->addWidget(m_btnDeletePatient);
    root->addLayout(bar);

    m_emptyTip = new QLabel(page);
    m_emptyTip->setObjectName(QStringLiteral("emptyTip"));
    m_emptyTip->setVisible(false);
    root->addWidget(m_emptyTip);

    m_patientModel = new PatientModel(this);
    m_sexDelegate = new SexDelegate(this);

    m_patientView = new QTableView(page);
    m_patientView->setObjectName(QStringLiteral("patientView"));
    m_patientView->setModel(m_patientModel);
    m_patientView->setItemDelegateForColumn(PatientModel::SexColumn, m_sexDelegate);
    m_patientView->setAlternatingRowColors(true);
    m_patientView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_patientView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_patientView->setEditTriggers(QAbstractItemView::DoubleClicked
                                   | QAbstractItemView::EditKeyPressed);
    m_patientView->verticalHeader()->setVisible(false);
    m_patientView->verticalHeader()->setDefaultSectionSize(30);
    m_patientView->horizontalHeader()->setStretchLastSection(true);
    m_patientView->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    QHeaderView *header = m_patientView->horizontalHeader();
    for (int column = PatientModel::IdColumn; column <= PatientModel::AgeColumn; ++column)
        header->setSectionResizeMode(column, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(PatientModel::CreatedColumn, QHeaderView::Stretch);
    root->addWidget(m_patientView, 1);

    connect(searchButton, &QPushButton::clicked, this, &MainWindow::onSearchPatients);
    connect(m_searchEdit, &QLineEdit::returnPressed, this, &MainWindow::onSearchPatients);
    connect(resetButton, &QPushButton::clicked, this, &MainWindow::onResetSearch);
    connect(addButton, &QPushButton::clicked, this, &MainWindow::onAddPatient);
    connect(m_btnEditPatient, &QPushButton::clicked, this, &MainWindow::onEditPatient);
    connect(m_btnDeletePatient, &QPushButton::clicked, this, &MainWindow::onDeletePatient);
    connect(m_patientView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &MainWindow::onPatientSelectionChanged);
    connect(m_sexDelegate, &QAbstractItemDelegate::commitData, this, [this](QWidget *) {
        QTimer::singleShot(0, this, &MainWindow::onInlinePatientEdit);
    });

    updatePatientPageState();
    return page;
}

QWidget *MainWindow::createDoctorPage()
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *root = new QVBoxLayout(page);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(8);

    QLabel *title = new QLabel(QStringLiteral("医生管理"), page);
    title->setObjectName(QStringLiteral("pageTitle"));
    root->addWidget(title);

    QLabel *subTitle = new QLabel(
        QStringLiteral("数据来自 Doctor 表，科室名称通过 Department 表关联查询得到（选做功能）。"), page);
    subTitle->setObjectName(QStringLiteral("pageSubTitle"));
    root->addWidget(subTitle);

    QHBoxLayout *bar = new QHBoxLayout;
    bar->setSpacing(8);
    QPushButton *addButton = new QPushButton(QStringLiteral("添加医生"), page);
    addButton->setObjectName(QStringLiteral("addDoctorButton"));
    QPushButton *deleteButton = new QPushButton(QStringLiteral("删除医生"), page);
    deleteButton->setObjectName(QStringLiteral("deleteDoctorButton"));
    QPushButton *refreshButton = new QPushButton(QStringLiteral("刷新"), page);
    bar->addWidget(addButton);
    bar->addWidget(deleteButton);
    bar->addWidget(refreshButton);
    bar->addStretch();
    m_doctorTip = new QLabel(page);
    m_doctorTip->setObjectName(QStringLiteral("hintLabel"));
    bar->addWidget(m_doctorTip);
    root->addLayout(bar);

    m_doctorModel = new QSqlQueryModel(this);
    m_doctorView = new QTableView(page);
    m_doctorView->setObjectName(QStringLiteral("doctorView"));
    m_doctorView->setModel(m_doctorModel);
    configureReadOnlyView(m_doctorView);
    root->addWidget(m_doctorView, 1);

    connect(addButton, &QPushButton::clicked, this, &MainWindow::onAddDoctor);
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::onDeleteDoctor);
    connect(refreshButton, &QPushButton::clicked, this, &MainWindow::refreshDoctorTable);

    refreshDoctorTable();
    return page;
}

QWidget *MainWindow::createDepartmentPage()
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *root = new QVBoxLayout(page);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(8);

    QLabel *title = new QLabel(QStringLiteral("科室管理"), page);
    title->setObjectName(QStringLiteral("pageTitle"));
    root->addWidget(title);

    QLabel *subTitle = new QLabel(
        QStringLiteral("维护 Department 表；科室下仍关联医生时，删除会被外键约束拦截（选做功能）。"), page);
    subTitle->setObjectName(QStringLiteral("pageSubTitle"));
    root->addWidget(subTitle);

    QHBoxLayout *bar = new QHBoxLayout;
    bar->setSpacing(8);
    QPushButton *addButton = new QPushButton(QStringLiteral("添加科室"), page);
    addButton->setObjectName(QStringLiteral("addDepartmentButton"));
    QPushButton *deleteButton = new QPushButton(QStringLiteral("删除科室"), page);
    deleteButton->setObjectName(QStringLiteral("deleteDepartmentButton"));
    QPushButton *refreshButton = new QPushButton(QStringLiteral("刷新"), page);
    bar->addWidget(addButton);
    bar->addWidget(deleteButton);
    bar->addWidget(refreshButton);
    bar->addStretch();
    m_departmentTip = new QLabel(page);
    m_departmentTip->setObjectName(QStringLiteral("hintLabel"));
    bar->addWidget(m_departmentTip);
    root->addLayout(bar);

    m_departmentModel = new QSqlQueryModel(this);
    m_departmentView = new QTableView(page);
    m_departmentView->setObjectName(QStringLiteral("departmentView"));
    m_departmentView->setModel(m_departmentModel);
    configureReadOnlyView(m_departmentView);
    root->addWidget(m_departmentView, 1);

    connect(addButton, &QPushButton::clicked, this, &MainWindow::onAddDepartment);
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::onDeleteDepartment);
    connect(refreshButton, &QPushButton::clicked, this, &MainWindow::refreshDepartmentTable);

    refreshDepartmentTable();
    return page;
}

QWidget *MainWindow::createHistoryPage()
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *root = new QVBoxLayout(page);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(8);

    QLabel *title = new QLabel(QStringLiteral("操作记录"), page);
    title->setObjectName(QStringLiteral("pageTitle"));
    root->addWidget(title);

    QLabel *subTitle = new QLabel(
        QStringLiteral("记录登录、退出以及患者的增 / 删 / 改等操作，存放于 History 表（选做功能）。"), page);
    subTitle->setObjectName(QStringLiteral("pageSubTitle"));
    root->addWidget(subTitle);

    QHBoxLayout *bar = new QHBoxLayout;
    QPushButton *refreshButton = new QPushButton(QStringLiteral("刷新记录"), page);
    refreshButton->setObjectName(QStringLiteral("refreshHistoryButton"));
    bar->addWidget(refreshButton);
    bar->addStretch();
    m_historyTip = new QLabel(page);
    m_historyTip->setObjectName(QStringLiteral("hintLabel"));
    bar->addWidget(m_historyTip);
    root->addLayout(bar);

    m_historyModel = new QSqlQueryModel(this);
    m_historyView = new QTableView(page);
    m_historyView->setObjectName(QStringLiteral("historyView"));
    m_historyView->setModel(m_historyModel);
    configureReadOnlyView(m_historyView);
    root->addWidget(m_historyView, 1);

    connect(refreshButton, &QPushButton::clicked, this, &MainWindow::refreshHistoryTable);

    refreshHistoryTable();
    return page;
}

void MainWindow::showPage(int page)
{
    if (page < 0 || page >= m_stack->count())
        return;

    m_stack->setCurrentIndex(page);
    if (m_actHome)
        m_actHome->setChecked(page == PageWelcome);
    if (m_actPatient)
        m_actPatient->setChecked(page == PagePatient);
    if (m_actDoctor)
        m_actDoctor->setChecked(page == PageDoctor);
    if (m_actDepartment)
        m_actDepartment->setChecked(page == PageDepartment);
    if (m_actHistory)
        m_actHistory->setChecked(page == PageHistory);
    if (m_actQuery)
        m_actQuery->setChecked(page == PageQuery);

    switch (page) {
    case PagePatient:
        updatePatientPageState();
        break;
    case PageDoctor:
        refreshDoctorTable();
        break;
    case PageDepartment:
        refreshDepartmentTable();
        break;
    case PageHistory:
        refreshHistoryTable();
        break;
    default:
        break;
    }

    setWindowTitle(QStringLiteral("%1 - %2　操作员：%3")
                       .arg(AppInfo::appTitle(), pageName(page), m_fullName));
    statusBar()->showMessage(QStringLiteral("当前页面：%1").arg(pageName(page)), 4000);
}

QString MainWindow::pageName(int page)
{
    switch (page) {
    case PageWelcome:    return QStringLiteral("首页");
    case PagePatient:    return QStringLiteral("患者管理");
    case PageDoctor:     return QStringLiteral("医生管理");
    case PageDepartment: return QStringLiteral("科室管理");
    case PageHistory:    return QStringLiteral("操作记录");
    case PageQuery:      return QStringLiteral("通用查询");
    default:             return QStringLiteral("首页");
    }
}

void MainWindow::applyPatientQuery(const QString &keyword)
{
    m_lastKeyword = keyword.trimmed();
    QString filter;
    if (!m_lastKeyword.isEmpty()) {
        QString escaped = m_lastKeyword;
        escaped.replace(QStringLiteral("'"), QStringLiteral("''"));
        const QString pattern = QStringLiteral("%") + escaped + QStringLiteral("%");
        filter = QStringLiteral("NAME LIKE '%1' OR ID_CARD LIKE '%1' OR MOBILEPHONE LIKE '%1'")
                     .arg(pattern);
    }

    m_patientModel->setFilter(filter);
    if (!m_patientModel->select()) {
        QMessageBox::warning(this, QStringLiteral("查询失败"),
                             m_patientModel->lastError().text().trimmed());
        return;
    }
    updatePatientPageState();

    const int rows = m_patientModel->rowCount();
    if (m_lastKeyword.isEmpty()) {
        statusBar()->showMessage(QStringLiteral("显示全部患者记录：%1 条").arg(rows), 4000);
    } else if (rows == 0) {
        statusBar()->showMessage(QStringLiteral("查询“%1”：没有匹配的记录").arg(m_lastKeyword), 4000);
    } else {
        statusBar()->showMessage(QStringLiteral("查询“%1”：共 %2 条记录").arg(m_lastKeyword).arg(rows), 4000);
    }
}

void MainWindow::setSearchKeyword(const QString &keyword)
{
    m_searchEdit->setText(keyword);
}

void MainWindow::onSearchPatients()
{
    applyPatientQuery(m_searchEdit->text());
}

void MainWindow::onResetSearch()
{
    m_searchEdit->clear();
    applyPatientQuery(QString());
}

void MainWindow::onAddPatient()
{
    PatientDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const Patient patient = dialog.patient();
    QString error;
    if (!m_patientModel->addPatient(patient, &error)) {
        QMessageBox::critical(this, QStringLiteral("添加失败"), error);
        return;
    }

    logEvent(QStringLiteral("新增患者：%1（身份证 %2）").arg(patient.name, patient.idCard));
    statusBar()->showMessage(QStringLiteral("已添加患者：%1").arg(patient.name), 5000);

    if (!m_lastKeyword.isEmpty()) {
        m_searchEdit->clear();
        applyPatientQuery(QString());
    } else {
        updatePatientPageState();
    }
}

void MainWindow::onEditPatient()
{
    const int row = currentPatientRow();
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先在表格中选择要修改的患者。"));
        return;
    }

    Patient patient = patientFromRecord(m_patientModel->record(row));
    PatientDialog dialog(this);
    dialog.setPatient(patient);
    if (dialog.exec() != QDialog::Accepted)
        return;

    const Patient updated = dialog.patient();
    QString error;
    if (!m_patientModel->updatePatient(updated, &error)) {
        QMessageBox::critical(this, QStringLiteral("修改失败"), error);
        return;
    }

    logEvent(QStringLiteral("修改患者信息：%1（ID %2）").arg(updated.name).arg(updated.id));
    statusBar()->showMessage(QStringLiteral("已更新患者：%1").arg(updated.name), 5000);
    updatePatientPageState();
}

void MainWindow::onDeletePatient()
{
    const int row = currentPatientRow();
    if (row < 0) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先在表格中选择要删除的患者。"));
        return;
    }

    const Patient patient = patientFromRecord(m_patientModel->record(row));
    const QString question =
        QStringLiteral("确定要删除患者“%1”（身份证号 %2）的记录吗？\n删除后不可恢复。")
            .arg(patient.name, patient.idCard);
    if (QMessageBox::question(this, QStringLiteral("删除确认"), question,
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
        != QMessageBox::Yes) {
        return;
    }

    QString error;
    if (!m_patientModel->deletePatient(patient.id, &error)) {
        QMessageBox::critical(this, QStringLiteral("删除失败"), error);
        return;
    }

    logEvent(QStringLiteral("删除患者：%1（身份证 %2）").arg(patient.name, patient.idCard));
    statusBar()->showMessage(QStringLiteral("已删除患者：%1").arg(patient.name), 5000);
    updatePatientPageState();
}

void MainWindow::onPatientSelectionChanged()
{
    updatePatientPageState();
}

void MainWindow::onInlinePatientEdit()
{
    if (!m_patientModel->isDirty())
        return;

    const int row = m_patientView->currentIndex().row();
    int patientId = 0;
    if (row >= 0)
        patientId = recordValue(m_patientModel->record(row), QStringLiteral("ID")).toInt();

    if (!m_patientModel->submitAll()) {
        const QString message = PatientModel::friendlySqlError(m_patientModel->lastError().text());
        m_patientModel->revertAll();
        m_patientModel->refresh();
        QMessageBox::warning(this, QStringLiteral("修改失败"), message);
        updatePatientPageState();
        return;
    }

    logEvent(QStringLiteral("修改患者信息（表格内编辑，ID %1）").arg(patientId));
    statusBar()->showMessage(QStringLiteral("表格内的修改已保存"), 4000);
    updatePatientPageState();
}

void MainWindow::updatePatientPageState()
{
    if (!m_patientModel || !m_emptyTip)
        return;

    const int rows = m_patientModel->rowCount();
    if (rows == 0) {
        m_emptyTip->setText(m_lastKeyword.isEmpty()
                                ? QStringLiteral("数据库中暂无患者记录，可点击“添加”录入第一条记录。")
                                : QStringLiteral("未找到包含“%1”的患者记录，请调整关键字后重试。")
                                      .arg(m_lastKeyword));
        m_emptyTip->setVisible(true);
    } else {
        m_emptyTip->setVisible(false);
    }

    const bool hasSelection = m_patientView && m_patientView->selectionModel()
                              && m_patientView->selectionModel()->hasSelection()
                              && rows > 0;
    m_btnEditPatient->setEnabled(hasSelection);
    m_btnDeletePatient->setEnabled(hasSelection);
}

int MainWindow::currentPatientRow() const
{
    if (!m_patientView)
        return -1;
    const QModelIndex index = m_patientView->currentIndex();
    if (!index.isValid() || !m_patientView->selectionModel()->hasSelection())
        return -1;
    return index.row();
}

int MainWindow::patientRowCount() const
{
    return m_patientModel ? m_patientModel->rowCount() : 0;
}

QSqlRecord MainWindow::patientRecordAt(int row) const
{
    if (!m_patientModel || row < 0 || row >= m_patientModel->rowCount())
        return QSqlRecord();
    return m_patientModel->record(row);
}

bool MainWindow::selectPatientRow(int row)
{
    if (!m_patientModel || !m_patientView || row < 0 || row >= m_patientModel->rowCount())
        return false;
    const QModelIndex index = m_patientModel->index(row, PatientModel::NameColumn);
    m_patientView->setCurrentIndex(index);
    m_patientView->selectionModel()->select(index,
                                            QItemSelectionModel::ClearAndSelect
                                                | QItemSelectionModel::Rows);
    return true;
}

bool MainWindow::editCell(int row, int column)
{
    if (!m_patientModel || !m_patientView || row < 0 || row >= m_patientModel->rowCount())
        return false;
    selectPatientRow(row);
    const QModelIndex index = m_patientModel->index(row, column);
    m_patientView->setCurrentIndex(index);
    m_patientView->edit(index);
    return true;
}

void MainWindow::onAddDoctor()
{
    DoctorDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral(
        "INSERT INTO Doctor (EMPLOYEE_NO, NAME, DEPARTMENT_ID) VALUES (?, ?, ?)"));
    query.addBindValue(dialog.employeeNo());
    query.addBindValue(dialog.doctorName());
    query.addBindValue(dialog.departmentId());
    if (!query.exec()) {
        QString message = query.lastError().text().trimmed();
        if (message.contains(QStringLiteral("UNIQUE"), Qt::CaseInsensitive))
            message = QStringLiteral("工号“%1”已存在，不能重复。").arg(dialog.employeeNo());
        QMessageBox::critical(this, QStringLiteral("添加失败"), message);
        return;
    }

    refreshDoctorTable();
    logEvent(QStringLiteral("新增医生：%1（工号 %2）").arg(dialog.doctorName(), dialog.employeeNo()));
    statusBar()->showMessage(QStringLiteral("已添加医生：%1").arg(dialog.doctorName()), 4000);
}

void MainWindow::onDeleteDoctor()
{
    const QModelIndex index = m_doctorView->currentIndex();
    if (!index.isValid() || !m_doctorView->selectionModel()->hasSelection()) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择要删除的医生。"));
        return;
    }

    const QSqlRecord record = m_doctorModel->record(index.row());
    const int id = record.value(3).toInt();
    const QString name = record.value(1).toString();
    const QString employeeNo = record.value(0).toString();

    const QString question = QStringLiteral("确定要删除医生“%1”（工号 %2）吗？").arg(name, employeeNo);
    if (QMessageBox::question(this, QStringLiteral("删除确认"), question,
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
        != QMessageBox::Yes) {
        return;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral("DELETE FROM Doctor WHERE ID = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("删除失败"),
                              query.lastError().text().trimmed());
        return;
    }

    refreshDoctorTable();
    logEvent(QStringLiteral("删除医生：%1（工号 %2）").arg(name, employeeNo));
    statusBar()->showMessage(QStringLiteral("已删除医生：%1").arg(name), 4000);
}

void MainWindow::onAddDepartment()
{
    DepartmentDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral("INSERT INTO Department (NAME) VALUES (?)"));
    query.addBindValue(dialog.departmentName());
    if (!query.exec()) {
        QString message = query.lastError().text().trimmed();
        if (message.contains(QStringLiteral("UNIQUE"), Qt::CaseInsensitive))
            message = QStringLiteral("科室“%1”已存在，不能重复。").arg(dialog.departmentName());
        QMessageBox::critical(this, QStringLiteral("添加失败"), message);
        return;
    }

    refreshDepartmentTable();
    logEvent(QStringLiteral("新增科室：%1").arg(dialog.departmentName()));
    statusBar()->showMessage(QStringLiteral("已添加科室：%1").arg(dialog.departmentName()), 4000);
}

void MainWindow::onDeleteDepartment()
{
    const QModelIndex index = m_departmentView->currentIndex();
    if (!index.isValid() || !m_departmentView->selectionModel()->hasSelection()) {
        QMessageBox::information(this, QStringLiteral("提示"), QStringLiteral("请先选择要删除的科室。"));
        return;
    }

    const QSqlRecord record = m_departmentModel->record(index.row());
    const int id = record.value(1).toInt();
    const QString name = record.value(0).toString();

    const QString question = QStringLiteral("确定要删除科室“%1”吗？").arg(name);
    if (QMessageBox::question(this, QStringLiteral("删除确认"), question,
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
        != QMessageBox::Yes) {
        return;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(QStringLiteral("DELETE FROM Department WHERE ID = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        QString message = query.lastError().text().trimmed();
        if (message.contains(QStringLiteral("FOREIGN KEY"), Qt::CaseInsensitive))
            message = QStringLiteral("科室“%1”下仍有关联的医生记录，请先删除或调整相关医生。").arg(name);
        QMessageBox::critical(this, QStringLiteral("删除失败"), message);
        return;
    }

    refreshDepartmentTable();
    logEvent(QStringLiteral("删除科室：%1").arg(name));
    statusBar()->showMessage(QStringLiteral("已删除科室：%1").arg(name), 4000);
}

void MainWindow::refreshDoctorTable()
{
    if (!m_doctorModel)
        return;
    m_doctorModel->setQuery(
        QStringLiteral("SELECT d.EMPLOYEE_NO AS 工号, d.NAME AS 姓名, "
                       "IFNULL(dp.NAME, '未分配科室') AS 科室, d.ID AS ID "
                       "FROM Doctor d LEFT JOIN Department dp ON d.DEPARTMENT_ID = dp.ID "
                       "ORDER BY d.ID"),
        DatabaseManager::instance().database());
    if (m_doctorModel->lastError().isValid()) {
        QMessageBox::warning(this, QStringLiteral("查询失败"),
                             m_doctorModel->lastError().text().trimmed());
        return;
    }
    m_doctorView->setColumnHidden(3, true);
    m_doctorView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_doctorTip->setText(QStringLiteral("共 %1 名医生").arg(m_doctorModel->rowCount()));
}

void MainWindow::refreshDepartmentTable()
{
    if (!m_departmentModel)
        return;
    m_departmentModel->setQuery(
        QStringLiteral("SELECT NAME AS 科室名称, ID AS ID FROM Department ORDER BY ID"),
        DatabaseManager::instance().database());
    if (m_departmentModel->lastError().isValid()) {
        QMessageBox::warning(this, QStringLiteral("查询失败"),
                             m_departmentModel->lastError().text().trimmed());
        return;
    }
    m_departmentView->setColumnHidden(1, true);
    m_departmentView->resizeColumnsToContents();
    m_departmentView->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_departmentTip->setText(QStringLiteral("共 %1 个科室").arg(m_departmentModel->rowCount()));
}

void MainWindow::refreshHistoryTable()
{
    if (!m_historyModel)
        return;
    m_historyModel->setQuery(
        QStringLiteral("SELECT u.FULLNAME AS 操作员, h.EVENT AS 操作内容, "
                       "h.TIMESTAMP AS 操作时间, h.ID AS ID "
                       "FROM History h LEFT JOIN User u ON h.USER_ID = u.ID "
                       "ORDER BY h.ID DESC"),
        DatabaseManager::instance().database());
    if (m_historyModel->lastError().isValid()) {
        QMessageBox::warning(this, QStringLiteral("查询失败"),
                             m_historyModel->lastError().text().trimmed());
        return;
    }
    m_historyView->setColumnHidden(3, true);
    m_historyView->resizeColumnsToContents();
    m_historyView->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_historyTip->setText(QStringLiteral("共 %1 条操作记录").arg(m_historyModel->rowCount()));
}

void MainWindow::runDemoQuery(const QString &sql)
{
    showPage(PageQuery);
    m_queryPage->runQuery(sql);
}

void MainWindow::logEvent(const QString &event, int userId)
{
    DatabaseManager::instance().logOperation(userId > 0 ? userId : m_userId, event);
}
