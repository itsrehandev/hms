
#include "system_monitor_screen.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QLineEdit>
#include <QComboBox>
#include <QGroupBox>
#include <QMessageBox>
#include <QTabWidget>
#include <QTableWidgetItem>
#include <QDateTime>
#include <QStringList>

SystemMonitorScreen::SystemMonitorScreen(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
    loadPerformanceData();
    loadActivityLogs();
}

void SystemMonitorScreen::setupUI()
{
    setStyleSheet(R"(
        QWidget { background: #f4f6f9; color: #263445; font-family: Arial; }
        QGroupBox { background: white; border: 1px solid #dce2e9;
                    border-radius: 8px; margin-top: 12px; padding: 12px; }
        QPushButton { background: #176b87; color: white; border: none;
                      padding: 9px 15px; border-radius: 5px; }
        QPushButton:hover { background: #12546b; }
        QLineEdit, QComboBox {
            background: white; border: 1px solid #ccd5df;
            border-radius: 5px; padding: 7px;
        }
        QTableWidget { background: white; gridline-color: #e3e8ee;
                       border: 1px solid #dce2e9; }
        QHeaderView::section { background: #e9eff4; padding: 8px;
                               border: none; font-weight: bold; }
        QTabWidget::pane { background: white; border: 1px solid #dce2e9; }
        QTabBar::tab { background: #e9eff4; padding: 10px 20px; }
        QTabBar::tab:selected { background: white; font-weight: bold; }
    )");

    auto *mainLayout = new QVBoxLayout(this);

    auto *title = new QLabel("System Monitor & Logs");
    title->setStyleSheet(
        "font-size: 24px; font-weight: bold; color: #174b60;");
    mainLayout->addWidget(title);

    mainLayout->addWidget(new QLabel(
        "Monitor algorithm performance and review system activity"));

    auto *tabs = new QTabWidget();

    // TAB 1: ALGORITHM PERFORMANCE

    auto *performanceTab = new QWidget();
    auto *performanceLayout = new QVBoxLayout(performanceTab);

    auto *summary = new QHBoxLayout();

    QStringList headings = {
        "Emergency Queue Size",
        "Total Patient Records",
        "Last Search Speed",
        "Last Sort Speed"
    };

    QStringList values = {"12", "1,250", "0.8 ms", "1.4 ms"};

    for (int i = 0; i < headings.size(); ++i) {
        auto *card = new QGroupBox();
        auto *cardLayout = new QVBoxLayout(card);

        auto *heading = new QLabel(headings[i]);
        auto *value = new QLabel(values[i]);

        value->setStyleSheet(
            "font-size: 22px; font-weight: bold; color: #176b87;");

        cardLayout->addWidget(heading);
        cardLayout->addWidget(value);
        summary->addWidget(card);
    }

    performanceLayout->addLayout(summary);

    auto *performanceHeading = new QLabel("Recent DSA Operations");
    performanceHeading->setStyleSheet(
        "font-size: 17px; font-weight: bold;");
    performanceLayout->addWidget(performanceHeading);

    performanceTable = new QTableWidget(0, 5);

    performanceTable->setHorizontalHeaderLabels({
        "Time", "Module", "Data Structure Used", "Action", "Speed"
    });

    performanceTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);

    performanceTable->setSelectionBehavior(
        QAbstractItemView::SelectRows);

    performanceTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers);

    performanceLayout->addWidget(performanceTable);

    auto *performanceButtons = new QHBoxLayout();

    auto *refreshBtn = new QPushButton("Refresh Performance");
    auto *clearBtn = new QPushButton("Clear Performance Table");

    performanceButtons->addWidget(refreshBtn);
    performanceButtons->addWidget(clearBtn);

    performanceLayout->addLayout(performanceButtons);

    tabs->addTab(performanceTab, "Algorithm Performance");

    // TAB 2: ACTIVITY LOGS

    auto *logsTab = new QWidget();
    auto *logsLayout = new QVBoxLayout(logsTab);

    auto *filters = new QHBoxLayout();

    logSearch = new QLineEdit();
    logSearch->setPlaceholderText("Search activity by keyword...");

    sectionFilter = new QComboBox();
    sectionFilter->addItems({
        "All Sections", "Emergency", "Patients",
        "Billing", "Parking"
    });

    filters->addWidget(logSearch, 2);
    filters->addWidget(sectionFilter);

    logsLayout->addLayout(filters);

    logsTable = new QTableWidget(0, 5);

    logsTable->setHorizontalHeaderLabels({
        "Time", "Section", "User", "Activity", "Status"
    });

    logsTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);

    logsTable->setSelectionBehavior(
        QAbstractItemView::SelectRows);

    logsTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers);

    logsLayout->addWidget(logsTable);

    auto *detailsLabel = new QLabel(
        "Select a log entry to view its full details.");
    detailsLabel->setStyleSheet(
        "color: #64748b; padding: 5px;");

    logsLayout->addWidget(detailsLabel);

    tabs->addTab(logsTab, "Activity Logs");

    mainLayout->addWidget(tabs);

    // CONNECTIONS

    connect(refreshBtn, &QPushButton::clicked,
            this, [this]() { refreshPerformance(); });

    connect(clearBtn, &QPushButton::clicked,
            this, [this]() { clearPerformance(); });

    connect(logSearch, &QLineEdit::textChanged,
            this, [this]() { filterLogs(); });

    connect(sectionFilter, &QComboBox::currentTextChanged,
            this, [this]() { filterLogs(); });

    connect(logsTable, &QTableWidget::cellClicked,
            this, [this](int row, int column) {
                showLogDetails(row, column);
            });
}

void SystemMonitorScreen::loadPerformanceData()
{
    QStringList times = {
        "10:05:12", "10:06:24", "10:08:41",
        "10:10:05", "10:12:30"
    };

    QStringList modules = {
        "Emergency", "Patients", "Appointments",
        "Doctors", "Laboratory"
    };

    QStringList structures = {
        "Priority Queue", "Array", "Queue",
        "Array", "Array"
    };

    QStringList actions = {
        "Insert Patient", "Search Patient", "Call Next",
        "Sort Doctors", "Add Lab Request"
    };

    QStringList speeds = {
        "0.9 ms", "0.8 ms", "1.2 ms",
        "1.4 ms", "0.7 ms"
    };

    for (int i = 0; i < times.size(); ++i) {
        int row = performanceTable->rowCount();
        performanceTable->insertRow(row);

        QStringList values = {
            times[i], modules[i], structures[i],
            actions[i], speeds[i]
        };

        for (int col = 0; col < values.size(); ++col) {
            performanceTable->setItem(
                row, col, new QTableWidgetItem(values[col]));
        }
    }
}

void SystemMonitorScreen::loadActivityLogs()
{
    QStringList times = {
        "10:05 AM", "10:08 AM", "10:12 AM",
        "10:15 AM", "10:20 AM", "10:25 AM",
        "10:30 AM", "10:35 AM"
    };

    QStringList sections = {
        "Emergency", "Patients", "Billing", "Parking",
        "Emergency", "Patients", "Billing", "Parking"
    };

    QStringList users = {
        "Admin", "Receptionist", "Cashier", "Admin",
        "Doctor", "Receptionist", "Cashier", "Admin"
    };

    QStringList activities = {
        "Emergency patient registered",
        "Patient record searched",
        "Payment voucher generated",
        "Parking slot assigned",
        "Patient priority updated",
        "Patient details updated",
        "Bill payment recorded",
        "Parking record updated"
    };

    QStringList statuses = {
        "Success", "Success", "Success", "Success",
        "Success", "Success", "Success", "Success"
    };

    for (int i = 0; i < times.size(); ++i) {
        int row = logsTable->rowCount();
        logsTable->insertRow(row);

        QStringList values = {
            times[i], sections[i], users[i],
            activities[i], statuses[i]
        };

        for (int col = 0; col < values.size(); ++col) {
            logsTable->setItem(
                row, col, new QTableWidgetItem(values[col]));
        }
    }
}

void SystemMonitorScreen::refreshPerformance()
{
    performanceTable->setRowCount(0);
    loadPerformanceData();

    QMessageBox::information(
        this, "Performance",
        "Performance table refreshed.");
}

void SystemMonitorScreen::clearPerformance()
{
    auto answer = QMessageBox::question(
        this, "Clear Performance",
        "Are you sure you want to clear the performance table?");

    if (answer == QMessageBox::Yes)
        performanceTable->setRowCount(0);
}

void SystemMonitorScreen::filterLogs()
{
    QString keyword = logSearch->text();
    QString section = sectionFilter->currentText();

    for (int row = 0; row < logsTable->rowCount(); ++row) {
        bool matchesKeyword = false;

        for (int col = 0; col < logsTable->columnCount(); ++col) {
            auto *item = logsTable->item(row, col);

            if (item && item->text().contains(
                            keyword, Qt::CaseInsensitive)) {
                matchesKeyword = true;
                break;
            }
        }

        bool matchesSection =
            section == "All Sections" ||
            logsTable->item(row, 1)->text() == section;

        logsTable->setRowHidden(
            row, !(matchesKeyword && matchesSection));
    }
}

void SystemMonitorScreen::showLogDetails(int row, int column)
{
    Q_UNUSED(column);

    if (row < 0)
        return;

    QString details =
        "Time: " + logsTable->item(row, 0)->text() +
        "\nSection: " + logsTable->item(row, 1)->text() +
        "\nUser: " + logsTable->item(row, 2)->text() +
        "\nActivity: " + logsTable->item(row, 3)->text() +
        "\nStatus: " + logsTable->item(row, 4)->text();

    QMessageBox::information(
        this, "Activity Log Details", details);
}
