// ReportsScreen.h  -  Task 6: Reports Center Screen (UI only)
#pragma once

#include <QDate>
#include <QList>
#include <QStringList>
#include <QWidget>

class QComboBox;
class QDateEdit;
class QLabel;
class QListWidget;
class QPushButton;
class QTableWidget;

class ReportsScreen : public QWidget
{
    Q_OBJECT
public:
    explicit ReportsScreen(QWidget *parent = nullptr);

    // MainWindow calls this after login so only the allowed reports are listed.
    void setRole(const QString &role);

private slots:
    void onReportSelected();
    void onGenerate();
    void onExportCsv();
    void onPrint();

private:
    // Describes one report. Backend phase: replace `rows` with a real query result.
    struct ReportDef {
        QString title;
        QStringList roles;          // who may see it
        QStringList headers;
        QList<QStringList> rows;    // PLACEHOLDER sample rows
        QList<int> sumColumns;      // columns that get a total in the summary line
    };

    void buildCatalog();
    void fillReportList();
    void clearResults();
    const ReportDef *selectedReport() const;
    QString summaryText(const ReportDef &def) const;

    QList<ReportDef> m_reports;
    QList<int> m_visibleIndexes;    // list row -> index in m_reports
    QString m_role = "Admin";

    QListWidget *m_list = nullptr;
    QLabel *m_heading = nullptr;
    QDateEdit *m_start = nullptr;
    QDateEdit *m_end = nullptr;
    QComboBox *m_category = nullptr;
    QTableWidget *m_table = nullptr;
    QLabel *m_summary = nullptr;
    QLabel *m_status = nullptr;
    QPushButton *m_csvBtn = nullptr;
    QPushButton *m_printBtn = nullptr;
};
