
#include "emergency_screen.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QTextEdit>
#include <QComboBox>
#include <QLineEdit>
#include <QMessageBox>
#include <QGroupBox>

EmergencyScreen::EmergencyScreen(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void EmergencyScreen::setupUI()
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
    )");

    auto *mainLayout = new QVBoxLayout(this);

    auto *title = new QLabel("Emergency Department");
    title->setStyleSheet("font-size: 24px; font-weight: bold; color: #174b60;");
    mainLayout->addWidget(title);

    auto *subtitle = new QLabel("Emergency patient triage and bed management");
    mainLayout->addWidget(subtitle);

    // Summary cards
    auto *summary = new QHBoxLayout();

    auto createCard = [&](QString heading, QString value, QLabel **output) {
        auto *card = new QGroupBox();
        auto *layout = new QVBoxLayout(card);
        auto *label = new QLabel(heading);
        *output = new QLabel(value);
        (*output)->setStyleSheet(
            "font-size: 25px; font-weight: bold; color: #176b87;");
        layout->addWidget(label);
        layout->addWidget(*output);
        summary->addWidget(card);
    };

    createCard("Critical Patients", "0", &criticalCount);
    createCard("Patients in Queue", "0", &queueCount);
    createCard("Available Beds", "8", &bedCount);
    mainLayout->addLayout(summary);

    // Search and filters
    auto *filters = new QHBoxLayout();
    auto *search = new QLineEdit();
    search->setPlaceholderText("Search patient by name or ID...");

    priorityFilter = new QComboBox();
    priorityFilter->addItems({"All Priorities", "Critical", "High",
                              "Medium", "Low"});

    filters->addWidget(search);
    filters->addWidget(priorityFilter);
    mainLayout->addLayout(filters);

    // Patient table
    patientTable = new QTableWidget(0, 6);
    patientTable->setHorizontalHeaderLabels(
        {"Patient ID", "Patient Name", "Complaint", "Priority", "Arrival", "Bed"});
    patientTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    patientTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    patientTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    mainLayout->addWidget(patientTable);

    // Actions
    auto *actions = new QHBoxLayout();

    auto *registerBtn = new QPushButton("Register Patient");
    auto *treatBtn = new QPushButton("Treat Next Patient");
    auto *undoBtn = new QPushButton("Undo Last Action");
    auto *priorityBtn = new QPushButton("Change Priority");
    auto *dischargeBtn = new QPushButton("Discharge Patient");

    actions->addWidget(registerBtn);
    actions->addWidget(treatBtn);
    actions->addWidget(undoBtn);
    actions->addWidget(priorityBtn);
    actions->addWidget(dischargeBtn);

    mainLayout->addLayout(actions);

    // Bed status and notes
    auto *bottom = new QHBoxLayout();

    auto *beds = new QGroupBox("Emergency Bed Status");
    auto *bedLayout = new QGridLayout(beds);

    for (int i = 0; i < 8; ++i) {
        auto *bed = new QLabel(QString("Bed %1\nFREE").arg(i + 1));
        bed->setAlignment(Qt::AlignCenter);
        bed->setMinimumHeight(55);
        bed->setStyleSheet(
            "background: #d9f2e3; color: #176b45; "
            "border-radius: 6px; font-weight: bold;");
        bedLayout->addWidget(bed, i / 4, i % 4);
    }

    auto *notesBox = new QGroupBox("Patient Triage Notes");
    auto *notesLayout = new QVBoxLayout(notesBox);
    notes = new QTextEdit();
    notes->setPlaceholderText("Write emergency notes for selected patient...");
    auto *saveNotes = new QPushButton("Save Notes");
    notesLayout->addWidget(notes);
    notesLayout->addWidget(saveNotes);

    bottom->addWidget(beds, 1);
    bottom->addWidget(notesBox, 1);
    mainLayout->addLayout(bottom);

    connect(registerBtn, &QPushButton::clicked,
            this, [this]() { registerPatient(); });

    connect(treatBtn, &QPushButton::clicked,
            this, [this]() { treatNextPatient(); });

    connect(undoBtn, &QPushButton::clicked,
            this, [this]() { undoAction(); });

    connect(priorityBtn, &QPushButton::clicked, this, [this]() {
        QMessageBox::information(this, "Priority",
                                 "Priority update form will be connected.");
    });

    connect(dischargeBtn, &QPushButton::clicked, this, [this]() {
        int row = patientTable->currentRow();
        if (row >= 0)
            patientTable->removeRow(row);
    });

    connect(saveNotes, &QPushButton::clicked, this, [this]() {
        QMessageBox::information(this, "Notes", "Notes saved successfully.");
    });

    connect(search, &QLineEdit::textChanged, this, [this](const QString &text) {
        for (int row = 0; row < patientTable->rowCount(); ++row) {
            bool match = patientTable->item(row, 0)->text().contains(
                             text, Qt::CaseInsensitive) ||
                         patientTable->item(row, 1)->text().contains(
                             text, Qt::CaseInsensitive);
            patientTable->setRowHidden(row, !match);
        }
    });
}

void EmergencyScreen::registerPatient()
{
    int row = patientTable->rowCount();
    patientTable->insertRow(row);

    QStringList values = {
        QString("E%1").arg(row + 1, 3, 10, QChar('0')),
        "New Patient",
        "Emergency",
        "High",
        "Walk-in",
        "Unassigned"
    };

    for (int col = 0; col < values.size(); ++col)
        patientTable->setItem(row, col, new QTableWidgetItem(values[col]));

    queueCount->setText(QString::number(patientTable->rowCount()));
    QMessageBox::information(this, "Registration",
                             "Demo patient registered. Edit details when the form is connected.");
}

void EmergencyScreen::treatNextPatient()
{
    if (patientTable->rowCount() == 0) {
        QMessageBox::information(this, "Queue", "No patients waiting.");
        return;
    }

    patientTable->selectRow(0);
    QMessageBox::information(this, "Treatment",
                             "Next priority patient selected.");
}

void EmergencyScreen::undoAction()
{
    QMessageBox::information(this, "Undo",
                             "Undo placeholder. Backend logic will be added later.");
}
