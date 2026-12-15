#include "ReportsScreen.h"
#include "OpsCommon.h"

#include <QComboBox>
#include <QDateEdit>
#include <QFile>
#include <QGroupBox>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTextStream>
#include <QVBoxLayout>

ReportsScreen::ReportsScreen(QWidget *parent) : QWidget(parent)
{
    setObjectName("repRoot");
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("#repRoot{background:#F4F8FC;}"
                  "QComboBox,QDateEdit{padding:6px;border:1px solid #90A4AE;border-radius:4px;"
                  "background:white;color:#263238;}"
                  "QGroupBox{font-weight:bold;color:#0D47A1;border:1px solid #CFD8DC;"
                  "border-radius:6px;margin-top:10px;background:white;}"
                  "QGroupBox::title{subcontrol-origin:margin;left:12px;padding:0 4px;}");

    buildCatalog();

    // ---- left: list of reports ----
    auto *listBox = new QGroupBox("Available Reports", this);
    m_list = new QListWidget(listBox);
    m_list->setWordWrap(true);
    m_list->setStyleSheet("QListWidget{border:none;color:#263238;}"
                          "QListWidget::item{padding:10px;border-bottom:1px solid #ECEFF1;}"
                          "QListWidget::item:selected{background:#BBDEFB;color:#0D47A1;}");
    auto *ll = new QVBoxLayout(listBox);
    ll->addWidget(m_list);
    listBox->setMinimumWidth(280);
    listBox->setMaximumWidth(340);

    // ---- right: filters + results ----
    m_heading = new QLabel("Select a report from the list", this);
    m_heading->setStyleSheet("font-size:16px;font-weight:bold;color:#263238;");

    m_start = new QDateEdit(QDate::currentDate().addDays(-30), this);
    m_end = new QDateEdit(QDate::currentDate(), this);
    for (auto *d : {m_start, m_end}) {
        d->setCalendarPopup(true);
        d->setDisplayFormat("dd MMM yyyy");
    }
    m_category = new QComboBox(this);
    m_category->addItems({"All Departments", "Emergency", "OPD", "Laboratory", "Billing",
                          "Parking", "Wards"});
    auto *genBtn = new QPushButton("Generate Report", this);
    OpsUi::stylePrimary(genBtn);

    auto *filters = new QHBoxLayout;
    filters->addWidget(new QLabel("Start Date:", this));
    filters->addWidget(m_start);
    filters->addWidget(new QLabel("End Date:", this));
    filters->addWidget(m_end);
    filters->addWidget(new QLabel("Department / Category:", this));
    filters->addWidget(m_category);
    filters->addStretch();
    filters->addWidget(genBtn);

    m_table = new QTableWidget(this);
    OpsUi::setupTable(m_table, {"Select a report and click Generate"});

    m_summary = new QLabel(this);
    m_summary->setWordWrap(true);
    m_summary->setStyleSheet("background:#E3F2FD;border:1px solid #90CAF9;border-radius:4px;"
                             "padding:8px;font-weight:bold;color:#0D47A1;");
    m_status = new QLabel(this);
    m_status->setStyleSheet("color:#607D8B;");

    m_csvBtn = new QPushButton("Export to CSV", this);
    OpsUi::styleSuccess(m_csvBtn);
    m_printBtn = new QPushButton("Print", this);
    OpsUi::stylePrimary(m_printBtn);
    auto *btns = new QHBoxLayout;
    btns->addWidget(m_status, 1);
    btns->addWidget(m_csvBtn);
    btns->addWidget(m_printBtn);

    auto *right = new QVBoxLayout;
    right->addWidget(m_heading);
    right->addLayout(filters);
    right->addWidget(m_table, 1);
    right->addWidget(m_summary);
    right->addLayout(btns);

    auto *body = new QHBoxLayout;
    body->setSpacing(14);
    body->addWidget(listBox);
    body->addLayout(right, 1);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(22, 18, 22, 18);
    root->setSpacing(12);
    root->addWidget(OpsUi::makeTitle("Reports Center", this));
    root->addLayout(body, 1);

    connect(m_list, &QListWidget::currentRowChanged, this, &ReportsScreen::onReportSelected);
    connect(genBtn, &QPushButton::clicked, this, &ReportsScreen::onGenerate);
    connect(m_csvBtn, &QPushButton::clicked, this, &ReportsScreen::onExportCsv);
    connect(m_printBtn, &QPushButton::clicked, this, &ReportsScreen::onPrint);

    clearResults();
    fillReportList();
}

void ReportsScreen::setRole(const QString &role)
{
    m_role = role;
    fillReportList();
}

void ReportsScreen::fillReportList()
{
    m_list->blockSignals(true);
    m_list->clear();
    m_visibleIndexes.clear();
    for (int i = 0; i < m_reports.size(); ++i) {
        if (m_reports[i].roles.contains(m_role)) {
            m_list->addItem(m_reports[i].title);
            m_visibleIndexes << i;
        }
    }
    m_list->blockSignals(false);
    clearResults();
    m_heading->setText("Select a report from the list");
    if (m_list->count() > 0) m_list->setCurrentRow(0);
}

void ReportsScreen::clearResults()
{
    m_table->clear();
    m_table->setRowCount(0);
    m_table->setColumnCount(1);
    m_table->setHorizontalHeaderLabels({"Select a report and click Generate"});
    m_summary->setText("Summary totals will appear here after you generate a report.");
    m_status->clear();
    m_csvBtn->setEnabled(false);
    m_printBtn->setEnabled(false);
}

const ReportsScreen::ReportDef *ReportsScreen::selectedReport() const
{
    const int row = m_list->currentRow();
    if (row < 0 || row >= m_visibleIndexes.size()) return nullptr;
    return &m_reports[m_visibleIndexes[row]];
}

void ReportsScreen::onReportSelected()
{
    const ReportDef *def = selectedReport();
    if (!def) return;
    m_heading->setText(def->title);
    clearResults();
}

void ReportsScreen::onGenerate()
{
    const ReportDef *def = selectedReport();
    if (!def) {
        QMessageBox::information(this, "Reports", "Please select a report from the list first.");
        return;
    }
    if (m_start->date() > m_end->date()) {
        QMessageBox::warning(this, "Invalid dates", "Start Date cannot be after End Date.");
        return;
    }

    // PLACEHOLDER: shows the sample rows. TODO (backend phase): run the real query using
    // m_start->date(), m_end->date() and m_category->currentText().
    m_table->clear();
    m_table->setColumnCount(def->headers.size());
    m_table->setHorizontalHeaderLabels(def->headers);
    m_table->setRowCount(0);
    for (const auto &row : def->rows) OpsUi::addRow(m_table, row);

    m_summary->setText(summaryText(*def));
    m_status->setText(QString("%1 row(s)  |  %2 to %3  |  %4")
                          .arg(def->rows.size())
                          .arg(m_start->date().toString("dd MMM yyyy"),
                               m_end->date().toString("dd MMM yyyy"), m_category->currentText()));
    m_csvBtn->setEnabled(true);
    m_printBtn->setEnabled(true);
}

QString ReportsScreen::summaryText(const ReportDef &def) const
{
    QStringList parts;
    for (int c : def.sumColumns) {
        double sum = 0;
        for (const auto &row : def.rows) sum += OpsUi::toNumber(row.value(c));
        parts << QString("%1: %2").arg(def.headers.value(c),
                                       QLocale(QLocale::English).toString(sum, 'f', 0));
    }
    return "TOTALS   " + parts.join("   |   ");
}

void ReportsScreen::onExportCsv()
{
    if (m_table->rowCount() == 0) return;
    const QString path = QFileDialog::getSaveFileName(this, "Export to CSV", "report.csv",
                                                      "CSV files (*.csv)");
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Export failed", "Could not write to:\n" + path);
        return;
    }
    auto quote = [](QString s) { s.replace('"', "\"\""); return "\"" + s + "\""; };
    QTextStream out(&f);
    QStringList head;
    for (int c = 0; c < m_table->columnCount(); ++c)
        head << quote(m_table->horizontalHeaderItem(c)->text());
    out << head.join(',') << "\n";
    for (int r = 0; r < m_table->rowCount(); ++r) {
        QStringList cells;
        for (int c = 0; c < m_table->columnCount(); ++c) cells << quote(m_table->item(r, c)->text());
        out << cells.join(',') << "\n";
    }
    f.close();
    QMessageBox::information(this, "Exported", "Report exported to:\n" + path);
}

void ReportsScreen::onPrint()
{
    if (m_table->rowCount() == 0) return;
    QString html = "<div style='font-family:sans-serif;'><h2 style='color:#0D47A1;'>Hospital Management "
                   "System</h2><h3>" + m_heading->text() + "</h3><p>Period: "
                   + m_start->date().toString("dd MMM yyyy") + " to "
                   + m_end->date().toString("dd MMM yyyy") + "</p>"
                   "<table border='1' cellspacing='0' cellpadding='5' width='100%'><tr>";
    for (int c = 0; c < m_table->columnCount(); ++c)
        html += "<th bgcolor='#1565C0'><font color='white'>"
                + m_table->horizontalHeaderItem(c)->text() + "</font></th>";
    html += "</tr>";
    for (int r = 0; r < m_table->rowCount(); ++r) {
        html += "<tr>";
        for (int c = 0; c < m_table->columnCount(); ++c)
            html += "<td>" + m_table->item(r, c)->text().toHtmlEscaped() + "</td>";
        html += "</tr>";
    }
    html += "</table><p><b>" + m_summary->text().toHtmlEscaped() + "</b></p></div>";
    OpsUi::showHtmlPreview(this, "Print Report", html, "report.pdf");
}

void ReportsScreen::buildCatalog()
{
    // PLACEHOLDER sample data for each of the 8 reports (roles follow the task sheet).
    m_reports = {
        {"Daily / Monthly Revenue by Department", {"Admin", "Cashier"},
         {"Department", "Vouchers", "Revenue (Rs)"},
         {{"Emergency", "58", "245000"}, {"OPD", "132", "198500"}, {"Laboratory", "87", "96400"},
          {"Parking", "210", "31500"}}, {1, 2}},

        {"Unpaid Vouchers & Pending Balances", {"Admin", "Cashier"},
         {"Voucher ID", "Patient", "Total (Rs)", "Paid (Rs)", "Balance (Rs)"},
         {{"V-1002", "Fatima Noor", "6500", "3000", "3500"}, {"V-1003", "Hassan Javed", "2500", "0", "2500"},
          {"V-1004", "Zainab Tariq", "4500", "0", "4500"}}, {2, 3, 4}},

        {"Emergency Cases & Priority Breakdown", {"Admin", "Triage Officer"},
         {"Priority", "Cases", "Avg Wait (min)"},
         {{"Critical", "12", "2"}, {"High", "25", "8"}, {"Medium", "41", "20"}, {"Low", "30", "45"}}, {1}},

        {"Doctor Appointments & Consultation Earnings", {"Admin", "Doctor"},
         {"Doctor", "Appointments", "Earnings (Rs)"},
         {{"Dr. Ahmed (Cardiology)", "64", "160000"}, {"Dr. Sara (Pediatrics)", "80", "120000"},
          {"Dr. Khalid (Orthopedics)", "52", "130000"}}, {1, 2}},

        {"Laboratory Tests & Pending Queue Summary", {"Admin", "Lab Tech"},
         {"Test", "Completed", "Pending"},
         {{"Blood CP", "120", "8"}, {"Liver Function", "45", "5"}, {"Urine R/E", "78", "3"},
          {"X-Ray", "60", "6"}}, {1, 2}},

        {"Staff Roster & Department Headcount", {"Admin"},
         {"Department", "Role", "Headcount"},
         {{"Emergency", "Nurse", "12"}, {"OPD", "Receptionist", "6"}, {"Laboratory", "Lab Technician", "8"},
          {"Billing", "Cashier", "5"}, {"Security", "Security Guard", "10"}}, {2}},

        {"Parking Occupancy & Daily Collection", {"Admin", "Parking Attendant"},
         {"Zone", "Vehicles", "Collection (Rs)"},
         {{"Staff", "35", "4200"}, {"Visitors", "148", "21800"}, {"Emergency", "27", "0"}}, {1, 2}},

        {"Complete Patient Visit Summary", {"Admin", "Doctor"},
         {"Patient ID", "Patient", "Visits", "Last Visit", "Total Billed (Rs)"},
         {{"P-001", "Ali Raza", "4", "10 Dec 2026", "12500"}, {"P-002", "Fatima Noor", "2", "11 Dec 2026", "6500"},
          {"P-003", "Hassan Javed", "1", "11 Dec 2026", "2500"}}, {2, 4}},
    };
}
