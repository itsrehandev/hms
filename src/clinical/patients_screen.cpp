
#include "patients_screen.h"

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
#include <QFormLayout>
#include <QDialog>
#include <QDialogButtonBox>

PatientsScreen::PatientsScreen(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void PatientsScreen::setupUI()
{
    setStyleSheet(R"(
        QWidget { background: #f4f6f9; color: #263445; font-family: Arial; }
        QGroupBox { background: white; border: 1px solid #dce2e9;
                    border-radius: 8px; margin-top: 12px; padding: 12px; }
        QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; }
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
    )");

    auto *layout = new QVBoxLayout(this);

    auto *title = new QLabel("Patients Management");
    title->setStyleSheet("font-size: 24px; font-weight: bold; color: #174b60;");
    layout->addWidget(title);

    layout->addWidget(new QLabel(
        "Manage patient records, personal information and medical history"));

    auto *summary = new QHBoxLayout();

    for (const auto &item : {
             QStringList{"Total Patients", "1,250"},
             QStringList{"Active Patients", "1,120"},
             QStringList{"New This Month", "85"},
             QStringList{"Discharged", "130"}
         }) {
        auto *card = new QGroupBox();
        auto *cardLayout = new QVBoxLayout(card);

        auto *heading = new QLabel(item[0]);
        auto *value = new QLabel(item[1]);
        value->setStyleSheet(
            "font-size: 24px; font-weight: bold; color: #176b87;");

        cardLayout->addWidget(heading);
        cardLayout->addWidget(value);
        summary->addWidget(card);
    }

    layout->addLayout(summary);

    auto *filters = new QHBoxLayout();

    searchInput = new QLineEdit();
    searchInput->setPlaceholderText("Search by patient name, ID or phone...");

    genderFilter = new QComboBox();
    genderFilter->addItems({"All Genders", "Male", "Female", "Other"});

    statusFilter = new QComboBox();
    statusFilter->addItems({"All Status", "Active", "Discharged"});

    filters->addWidget(searchInput, 2);
    filters->addWidget(genderFilter);
    filters->addWidget(statusFilter);

    layout->addLayout(filters);

    patientTable = new QTableWidget(0, 7);
    patientTable->setHorizontalHeaderLabels({
        "Patient ID", "Full Name", "Age", "Gender",
        "Phone Number", "Blood Group", "Status"
    });

    patientTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);
    patientTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    patientTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(patientTable);

    auto *buttons = new QHBoxLayout();

    auto *addBtn = new QPushButton("Add Patient");
    auto *editBtn = new QPushButton("Edit Patient");
    auto *deleteBtn = new QPushButton("Delete Patient");
    auto *historyBtn = new QPushButton("Medical History");
    auto *refreshBtn = new QPushButton("Refresh");

    buttons->addWidget(addBtn);
    buttons->addWidget(editBtn);
    buttons->addWidget(deleteBtn);
    buttons->addWidget(historyBtn);
    buttons->addWidget(refreshBtn);

    layout->addLayout(buttons);

    auto *details = new QGroupBox("Patient Details");
    auto *detailsLayout = new QGridLayout(details);

    detailsLayout->addWidget(new QLabel("Select a patient to view details."), 0, 0);
    detailsLayout->addWidget(new QLabel("Address: Not selected"), 1, 0);
    detailsLayout->addWidget(new QLabel("Emergency Contact: Not selected"), 0, 1);
    detailsLayout->addWidget(new QLabel("Last Visit: Not selected"), 1, 1);

    layout->addWidget(details);

    connect(addBtn, &QPushButton::clicked,
            this, [this]() { addPatient(); });

    connect(editBtn, &QPushButton::clicked,
            this, [this]() { editPatient(); });

    connect(deleteBtn, &QPushButton::clicked,
            this, [this]() { deletePatient(); });

    connect(historyBtn, &QPushButton::clicked, this, [this]() {
        QMessageBox::information(this, "Medical History",
                                 "Medical history view will be connected.");
    });

    connect(refreshBtn, &QPushButton::clicked, this, [this]() {
        searchInput->clear();
        genderFilter->setCurrentIndex(0);
        statusFilter->setCurrentIndex(0);
    });

    connect(searchInput, &QLineEdit::textChanged, this,
            [this](const QString &text) {
        for (int row = 0; row < patientTable->rowCount(); ++row) {
            bool match = false;

            for (int col = 0; col < 5; ++col) {
                auto *cell = patientTable->item(row, col);
                if (cell && cell->text().contains(
                                text, Qt::CaseInsensitive)) {
                    match = true;
                    break;
                }
            }

            patientTable->setRowHidden(row, !match);
        }
    });

    connect(genderFilter, &QComboBox::currentTextChanged, this,
            [this](const QString &gender) {
        for (int row = 0; row < patientTable->rowCount(); ++row) {
            auto *cell = patientTable->item(row, 3);
            patientTable->setRowHidden(
                row, gender != "All Genders" &&
                     (!cell || cell->text() != gender));
        }
    });
}

void PatientsScreen::addPatient()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Add New Patient");
    dialog.setMinimumWidth(350);

    QFormLayout form(&dialog);

    QLineEdit name, age, phone;
    QComboBox gender, blood, status;

    gender.addItems({"Male", "Female", "Other"});
    blood.addItems({"A+", "A-", "B+", "B-", "AB+", "AB-", "O+", "O-"});
    status.addItems({"Active", "Discharged"});

    form.addRow("Full Name:", &name);
    form.addRow("Age:", &age);
    form.addRow("Gender:", &gender);
    form.addRow("Phone:", &phone);
    form.addRow("Blood Group:", &blood);
    form.addRow("Status:", &status);

    QDialogButtonBox buttons(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

    form.addRow(&buttons);

    connect(&buttons, &QDialogButtonBox::accepted,
            &dialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected,
            &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted)
        return;

    int row = patientTable->rowCount();
    patientTable->insertRow(row);

    QStringList values = {
        QString("P%1").arg(row + 1, 3, 10, QChar('0')),
        name.text(),
        age.text(),
        gender.currentText(),
        phone.text(),
        blood.currentText(),
        status.currentText()
    };

    for (int col = 0; col < values.size(); ++col)
        patientTable->setItem(
            row, col, new QTableWidgetItem(values[col]));
}

void PatientsScreen::editPatient()
{
    int row = patientTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(this, "Edit Patient",
                             "Please select a patient first.");
        return;
    }

    QMessageBox::information(this, "Edit Patient",
                             "Patient editing form will be connected.");
}

void PatientsScreen::deletePatient()
{
    int row = patientTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(this, "Delete Patient",
                             "Please select a patient first.");
        return;
    }

    patientTable->removeRow(row);
}
