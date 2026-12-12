
#include "laboratory_screen.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QLineEdit>
#include <QComboBox>
#include <QGroupBox>
#include <QMessageBox>
#include <QDialog>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QTabWidget>
#include <QTextEdit>

LaboratoryScreen::LaboratoryScreen(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void LaboratoryScreen::setupUI()
{
    setStyleSheet(R"(
        QWidget { background: #f4f6f9; color: #263445; font-family: Arial; }
        QGroupBox { background: white; border: 1px solid #dce2e9;
                    border-radius: 8px; margin-top: 12px; padding: 12px; }
        QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; }
        QPushButton { background: #176b87; color: white; border: none;
                      padding: 9px 15px; border-radius: 5px; }
        QPushButton:hover { background: #12546b; }
        QLineEdit, QComboBox, QTextEdit {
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

    auto *title = new QLabel("Laboratory Management");
    title->setStyleSheet(
        "font-size: 24px; font-weight: bold; color: #174b60;");
    mainLayout->addWidget(title);

    mainLayout->addWidget(new QLabel(
        "Manage laboratory requests, test progress and patient results"));

    auto *summary = new QHBoxLayout();

    QStringList headings = {
        "Total Requests", "Pending Samples",
        "In Progress", "Completed Tests"
    };

    QStringList values = {"64", "12", "18", "34"};

    for (int i = 0; i < headings.size(); ++i) {
        auto *card = new QGroupBox();
        auto *cardLayout = new QVBoxLayout(card);

        auto *heading = new QLabel(headings[i]);
        auto *value = new QLabel(values[i]);
        value->setStyleSheet(
            "font-size: 24px; font-weight: bold; color: #176b87;");

        cardLayout->addWidget(heading);
        cardLayout->addWidget(value);
        summary->addWidget(card);
    }

    mainLayout->addLayout(summary);

    auto *tabs = new QTabWidget();

    // TAB 1: LAB TEST REQUESTS

    auto *requestsTab = new QWidget();
    auto *requestsLayout = new QVBoxLayout(requestsTab);

    auto *filters = new QHBoxLayout();

    searchInput = new QLineEdit();
    searchInput->setPlaceholderText(
        "Search by patient name or request ID...");

    statusFilter = new QComboBox();
    statusFilter->addItems({
        "All Status", "Requested", "Sample Collected",
        "In Progress", "Completed"
    });

    filters->addWidget(searchInput, 2);
    filters->addWidget(statusFilter);

    requestsLayout->addLayout(filters);

    requestTable = new QTableWidget(0, 7);
    requestTable->setHorizontalHeaderLabels({
        "Request ID", "Patient Name", "Doctor",
        "Test Name", "Priority", "Request Date", "Status"
    });

    requestTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);
    requestTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    requestTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    requestsLayout->addWidget(requestTable);

    auto *requestButtons = new QHBoxLayout();

    auto *newRequestBtn = new QPushButton("New Lab Order");
    auto *statusBtn = new QPushButton("Update Status");
    auto *resultsBtn = new QPushButton("Enter / View Results");
    auto *billingBtn = new QPushButton("Go to Billing");

    requestButtons->addWidget(newRequestBtn);
    requestButtons->addWidget(statusBtn);
    requestButtons->addWidget(resultsBtn);
    requestButtons->addWidget(billingBtn);

    requestsLayout->addLayout(requestButtons);

    tabs->addTab(requestsTab, "Lab Test Requests");

    // TAB 2: AVAILABLE TESTS CATALOG

    auto *catalogTab = new QWidget();
    auto *catalogLayout = new QVBoxLayout(catalogTab);

    auto *catalogDescription = new QLabel(
        "Available hospital laboratory tests and their standard details");
    catalogLayout->addWidget(catalogDescription);

    catalogTable = new QTableWidget(0, 5);
    catalogTable->setHorizontalHeaderLabels({
        "Test ID", "Test Name", "Category", "Fee (PKR)", "Normal Range"
    });

    catalogTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);
    catalogTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    catalogTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    catalogLayout->addWidget(catalogTable);

    auto *catalogButtons = new QHBoxLayout();

    auto *addTestBtn = new QPushButton("Add Test Type");
    auto *editTestBtn = new QPushButton("Edit Test");
    auto *deleteTestBtn = new QPushButton("Delete Test");

    catalogButtons->addWidget(addTestBtn);
    catalogButtons->addWidget(editTestBtn);
    catalogButtons->addWidget(deleteTestBtn);

    catalogLayout->addLayout(catalogButtons);

    tabs->addTab(catalogTab, "Available Tests Catalog");

    mainLayout->addWidget(tabs);

    // REQUEST BUTTON CONNECTIONS

    connect(newRequestBtn, &QPushButton::clicked,
            this, [this]() { addLabRequest(); });

    connect(statusBtn, &QPushButton::clicked,
            this, [this]() { updateRequestStatus(); });

    connect(resultsBtn, &QPushButton::clicked,
            this, [this]() { showResults(); });

    connect(billingBtn, &QPushButton::clicked, this, [this]() {
        QMessageBox::information(
            this, "Billing",
            "Billing module will be connected by the main application.");
    });

    // CATALOG BUTTON CONNECTIONS

    connect(addTestBtn, &QPushButton::clicked,
            this, [this]() { addTest(); });

    connect(editTestBtn, &QPushButton::clicked,
            this, [this]() { editTest(); });

    connect(deleteTestBtn, &QPushButton::clicked,
            this, [this]() { deleteTest(); });

    // SEARCH FILTER

    connect(searchInput, &QLineEdit::textChanged, this,
            [this](const QString &text) {
        for (int row = 0; row < requestTable->rowCount(); ++row) {
            bool match = false;

            for (int col = 0; col < 2; ++col) {
                auto *cell = requestTable->item(row, col);

                if (cell && cell->text().contains(
                                text, Qt::CaseInsensitive)) {
                    match = true;
                    break;
                }
            }

            requestTable->setRowHidden(row, !match);
        }
    });

    connect(statusFilter, &QComboBox::currentTextChanged, this,
            [this](const QString &status) {
        for (int row = 0; row < requestTable->rowCount(); ++row) {
            auto *cell = requestTable->item(row, 6);

            requestTable->setRowHidden(
                row, status != "All Status" &&
                     (!cell || cell->text() != status));
        }
    });
}

void LaboratoryScreen::addLabRequest()
{
    QDialog dialog(this);
    dialog.setWindowTitle("New Lab Order");
    dialog.setMinimumWidth(350);

    QFormLayout form(&dialog);

    QLineEdit patient, doctor;
    QComboBox test, priority;

    test.addItems({
        "Complete Blood Count (CBC)",
        "Blood Glucose",
        "Lipid Profile",
        "Liver Function Test",
        "Kidney Function Test",
        "Urine Complete Examination",
        "Thyroid Profile",
        "Other"
    });

    priority.addItems({"Routine", "Urgent"});

    form.addRow("Patient Name:", &patient);
    form.addRow("Doctor:", &doctor);
    form.addRow("Test:", &test);
    form.addRow("Priority:", &priority);

    QDialogButtonBox buttons(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

    form.addRow(&buttons);

    connect(&buttons, &QDialogButtonBox::accepted,
            &dialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected,
            &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted)
        return;

    int row = requestTable->rowCount();
    requestTable->insertRow(row);

    QStringList values = {
        QString("LAB-%1").arg(row + 1, 3, 10, QChar('0')),
        patient.text(),
        doctor.text(),
        test.currentText(),
        priority.currentText(),
        QDate::currentDate().toString("dd MMM yyyy"),
        "Requested"
    };

    for (int col = 0; col < values.size(); ++col) {
        requestTable->setItem(
            row, col, new QTableWidgetItem(values[col]));
    }
}

void LaboratoryScreen::updateRequestStatus()
{
    int row = requestTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(this, "Update Status",
                             "Select a lab request first.");
        return;
    }

    QString current = requestTable->item(row, 6)->text();

    QStringList statuses = {
        "Requested", "Sample Collected",
        "In Progress", "Completed"
    };

    int index = statuses.indexOf(current);

    if (index >= 0 && index < statuses.size() - 1) {
        requestTable->item(row, 6)->setText(statuses[index + 1]);

        QMessageBox::information(
            this, "Status Updated",
            "Lab request status updated successfully.");
    } else {
        QMessageBox::information(
            this, "Status",
            "This request is already completed.");
    }
}

void LaboratoryScreen::showResults()
{
    int row = requestTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(this, "Lab Results",
                             "Select a lab request first.");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Enter / View Lab Results");
    dialog.setMinimumSize(400, 300);

    QVBoxLayout layout(&dialog);

    layout.addWidget(new QLabel(
        "Patient: " + requestTable->item(row, 1)->text()));

    layout.addWidget(new QLabel(
        "Test: " + requestTable->item(row, 3)->text()));

    QLineEdit result;
    result.setPlaceholderText("Enter test values...");

    QTextEdit remarks;
    remarks.setPlaceholderText("Technician remarks...");

    layout.addWidget(new QLabel("Test Values:"));
    layout.addWidget(&result);

    layout.addWidget(new QLabel("Technician Remarks:"));
    layout.addWidget(&remarks);

    QDialogButtonBox buttons(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

    buttons.button(QDialogButtonBox::Ok)->setText("Save Results");
    layout.addWidget(&buttons);

    connect(&buttons, &QDialogButtonBox::accepted,
            &dialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected,
            &dialog, &QDialog::reject);

    if (dialog.exec() == QDialog::Accepted) {
        QMessageBox::information(
            this, "Results",
            "Results saved for the selected lab request.");
    }
}

void LaboratoryScreen::addTest()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Add Test Type");

    QFormLayout form(&dialog);

    QLineEdit name, category, fee, range;

    form.addRow("Test Name:", &name);
    form.addRow("Category:", &category);
    form.addRow("Fee (PKR):", &fee);
    form.addRow("Normal Range:", &range);

    QDialogButtonBox buttons(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

    form.addRow(&buttons);

    connect(&buttons, &QDialogButtonBox::accepted,
            &dialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected,
            &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted)
        return;

    int row = catalogTable->rowCount();
    catalogTable->insertRow(row);

    QStringList values = {
        QString("T%1").arg(row + 1, 3, 10, QChar('0')),
        name.text(),
        category.text(),
        fee.text(),
        range.text()
    };

    for (int col = 0; col < values.size(); ++col) {
        catalogTable->setItem(
            row, col, new QTableWidgetItem(values[col]));
    }
}

void LaboratoryScreen::editTest()
{
    int row = catalogTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(this, "Edit Test",
                             "Select a test first.");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Edit Test Type");

    QFormLayout form(&dialog);

    QLineEdit name, category, fee, range;

    name.setText(catalogTable->item(row, 1)->text());
    category.setText(catalogTable->item(row, 2)->text());
    fee.setText(catalogTable->item(row, 3)->text());
    range.setText(catalogTable->item(row, 4)->text());

    form.addRow("Test Name:", &name);
    form.addRow("Category:", &category);
    form.addRow("Fee (PKR):", &fee);
    form.addRow("Normal Range:", &range);

    QDialogButtonBox buttons(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

    form.addRow(&buttons);

    connect(&buttons, &QDialogButtonBox::accepted,
            &dialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected,
            &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted)
        return;

    catalogTable->item(row, 1)->setText(name.text());
    catalogTable->item(row, 2)->setText(category.text());
    catalogTable->item(row, 3)->setText(fee.text());
    catalogTable->item(row, 4)->setText(range.text());
}

void LaboratoryScreen::deleteTest()
{
    int row = catalogTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(this, "Delete Test",
                             "Select a test first.");
        return;
    }

    catalogTable->removeRow(row);
}
