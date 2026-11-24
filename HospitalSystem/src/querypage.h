#ifndef QUERYPAGE_H
#define QUERYPAGE_H

#include <QWidget>

class QComboBox;
class QPlainTextEdit;
class QTableView;
class QLabel;
class QSqlQueryModel;

// 通用查询页：用 QSqlQuery 执行 SQL，再把结果交给 QSqlQueryModel 绑定到 QTableView。
// 只允许 SELECT / PRAGMA / WITH 语句，避免误改数据库。
class QueryPage : public QWidget
{
    Q_OBJECT
public:
    explicit QueryPage(QWidget *parent = nullptr);

    void runQuery(const QString &sql);
    QString currentSql() const;

public slots:
    void onExecute();
    void onPresetChanged(int index);

private:
    void buildUi();
    void executeSql(const QString &sql);

    QComboBox *m_presetCombo = nullptr;
    QPlainTextEdit *m_sqlEdit = nullptr;
    QTableView *m_view = nullptr;
    QLabel *m_statusLabel = nullptr;
    QSqlQueryModel *m_model = nullptr;
};

#endif // QUERYPAGE_H
