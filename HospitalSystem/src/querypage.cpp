#include "querypage.h"

#include <QComboBox>
#include <QFont>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QTableView>
#include <QVBoxLayout>

#include "common.h"
#include "databasemanager.h"

namespace {
struct QueryPreset
{
    const char *label;
    const char *sql;
};

const QueryPreset kPresets[] = {
    {"自定义 SQL", ""},
    {"患者总数与平均年龄",
     "SELECT COUNT(*) AS 患者人数, ROUND(AVG(AGE), 1) AS 平均年龄 FROM Patient"},
    {"按性别统计患者人数",
     "SELECT SEX AS 性别, COUNT(*) AS 人数 FROM Patient GROUP BY SEX ORDER BY 人数 DESC"},
    {"各科室医生人数",
     "SELECT dp.NAME AS 科室, COUNT(d.ID) AS 医生人数 FROM Department dp "
     "LEFT JOIN Doctor d ON d.DEPARTMENT_ID = dp.ID GROUP BY dp.ID, dp.NAME ORDER BY 医生人数 DESC"},
    {"60 岁及以上患者",
     "SELECT ID, NAME AS 姓名, SEX AS 性别, AGE AS 年龄, MOBILEPHONE AS 手机号 "
     "FROM Patient WHERE AGE >= 60 ORDER BY AGE DESC"},
    {"最近 10 条操作记录",
     "SELECT h.TIMESTAMP AS 时间, u.FULLNAME AS 操作员, h.EVENT AS 操作内容 "
     "FROM History h LEFT JOIN User u ON h.USER_ID = u.ID ORDER BY h.ID DESC LIMIT 10"},
    {"查看 Patient 表结构", "PRAGMA table_info(Patient)"}
};
} // namespace

QueryPage::QueryPage(QWidget *parent)
    : QWidget(parent)
{
    buildUi();

    QSqlQuery query(DatabaseManager::instance().database());
    if (query.exec(QStringLiteral("SELECT COUNT(*) FROM Patient")) && query.next()) {
        m_statusLabel->setText(QStringLiteral("当前数据库共有 %1 条患者记录，可直接执行下面的查询模板。")
                                   .arg(query.value(0).toInt()));
    }
}

void QueryPage::buildUi()
{
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(8);

    QLabel *title = new QLabel(QStringLiteral("通用查询"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    root->addWidget(title);

    QLabel *subTitle = new QLabel(
        QStringLiteral("用 QSqlQuery 执行 SQL，结果通过 QSqlQueryModel 绑定到表格；仅允许 SELECT / PRAGMA / WITH 语句。"),
        this);
    subTitle->setObjectName(QStringLiteral("pageSubTitle"));
    root->addWidget(subTitle);

    QHBoxLayout *bar = new QHBoxLayout;
    bar->addWidget(new QLabel(QStringLiteral("查询模板："), this));
    m_presetCombo = new QComboBox(this);
    m_presetCombo->setObjectName(QStringLiteral("presetCombo"));
    m_presetCombo->setMinimumWidth(220);
    for (const QueryPreset &preset : kPresets)
        m_presetCombo->addItem(QString::fromUtf8(preset.label), QString::fromUtf8(preset.sql));
    bar->addWidget(m_presetCombo);
    QPushButton *executeButton = new QPushButton(QStringLiteral("执行查询"), this);
    executeButton->setObjectName(QStringLiteral("executeButton"));
    executeButton->setStyleSheet(QStringLiteral("QPushButton { background:#2F6FED; color:#FFFFFF; "
                                                "border:1px solid #2F6FED; font-weight:600; padding:5px 20px; }"));
    bar->addWidget(executeButton);
    bar->addStretch();
    root->addLayout(bar);

    m_sqlEdit = new QPlainTextEdit(this);
    m_sqlEdit->setObjectName(QStringLiteral("sqlEdit"));
    m_sqlEdit->setFixedHeight(78);
    QFont mono(QStringLiteral("Consolas"));
    mono.setPointSize(10);
    m_sqlEdit->setFont(mono);
    m_sqlEdit->setPlaceholderText(QStringLiteral("在此输入 SQL 语句，例如：SELECT * FROM Patient WHERE AGE > 50"));
    root->addWidget(m_sqlEdit);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("queryStatus"));
    root->addWidget(m_statusLabel);

    m_model = new QSqlQueryModel(this);
    m_view = new QTableView(this);
    m_view->setObjectName(QStringLiteral("queryView"));
    m_view->setModel(m_model);
    m_view->setAlternatingRowColors(true);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->verticalHeader()->setVisible(false);
    m_view->horizontalHeader()->setStretchLastSection(true);
    root->addWidget(m_view, 1);

    connect(executeButton, &QPushButton::clicked, this, &QueryPage::onExecute);
    connect(m_presetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &QueryPage::onPresetChanged);
}

QString QueryPage::currentSql() const
{
    return m_sqlEdit->toPlainText();
}

void QueryPage::onPresetChanged(int index)
{
    if (index <= 0 || index >= int(sizeof(kPresets) / sizeof(kPresets[0])))
        return;
    const QString sql = QString::fromUtf8(kPresets[index].sql);
    m_sqlEdit->setPlainText(sql);
    executeSql(sql);
}

void QueryPage::onExecute()
{
    executeSql(m_sqlEdit->toPlainText());
}

void QueryPage::runQuery(const QString &sql)
{
    m_sqlEdit->setPlainText(sql);
    executeSql(sql);
}

void QueryPage::executeSql(const QString &sql)
{
    const QString text = sql.trimmed();
    m_statusLabel->setStyleSheet(QString());
    if (text.isEmpty()) {
        m_statusLabel->setText(QStringLiteral("请输入要执行的 SQL 语句。"));
        return;
    }

    const QString upper = text.toUpper();
    if (!upper.startsWith(QStringLiteral("SELECT"))
        && !upper.startsWith(QStringLiteral("PRAGMA"))
        && !upper.startsWith(QStringLiteral("WITH"))) {
        m_statusLabel->setStyleSheet(QStringLiteral("color:#B45309;"));
        m_statusLabel->setText(QStringLiteral("只允许执行 SELECT / PRAGMA / WITH 查询语句，"
                                              "增删改请使用“患者管理”页面。"));
        return;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    if (!query.exec(text)) {
        m_statusLabel->setStyleSheet(QStringLiteral("color:#B91C1C;"));
        m_statusLabel->setText(QStringLiteral("执行失败：%1").arg(query.lastError().text().trimmed()));
        return;
    }

    m_model->setQuery(query);
    m_view->resizeColumnsToContents();

    const int rows = m_model->rowCount();
    if (rows == 0) {
        m_statusLabel->setStyleSheet(QStringLiteral("color:#B45309;"));
        m_statusLabel->setText(QStringLiteral("查询成功，但没有满足条件的记录（0 行）。"));
    } else {
        m_statusLabel->setStyleSheet(QStringLiteral("color:#166534;"));
        m_statusLabel->setText(QStringLiteral("查询成功，共返回 %1 行（%2 列）。")
                                   .arg(rows).arg(m_model->columnCount()));
    }
}
