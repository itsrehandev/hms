
#include "appointments_screen.h"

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
#include <QDateEdit>
#include <QTimeEdit>

AppointmentsScreen::AppointmentsScreen(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void AppointmentsScreen::setupUI()
{
    setStyleSheet(R"(
        QWidget { background: #f4f6f9; color: #263445; font-family: Arial; }
        QGroupBox { background: white; border: 1px solid #dce2e9;
                    border-radius: 8px; margin-top: 12px; padding: 12px; }
        QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; }
        QPushButton { background: #176b87; color: white; border: none;
                      padding: 9px 15px; border-radius: 5px; }
        QPushButton:hover { background: #12546b; }
        QLineEdit, QComboBox, QDateEdit, QTimeEdit {
            background: white; border: 1px solid #ccd5df;
            border-radius: 5px; padding: 7px;
        }
        QTableWidget { background: white; gridline-color: #e3e8ee;
                       border: 1px solid #dce2e9; }
        QHeaderView::section { background: #e9eff4; padding: 8px;
                               border: none; font-weight: bold; }
    )");

    auto *layout = new QVBoxLayout(this);

    auto *title = new QLabel("Appointments & OPD Queue");
    title->setStyleSheet("font-size: 24px; font-weight: bold; color: #174b60;");
    layout->addWidget(title);

    layout->addWidget(new QLabel(
        "Schedule appointments and manage the outpatient department queue"));

    auto *summary = new QHBoxLayout();

    QStringList headings = {
        "Today's Appointments", "Waiting Patients",
        "Completed", "Cancelled"
    };

    QStringList values = {"48", "12", "30", "6"};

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

    layout->addLayout(summary);

    auto *filters = new QHBoxLayout();

    searchInput = new QLineEdit();
    searchInput->setPlaceholderText(
        "Search by patient name, ID or doctor...");

    statusFilter = new QComboBox();
    statusFilter->addItems({
        "All Status", "Scheduled", "Waiting",
        "In Progress", "Completed", "Cancelled"
    });

    filters->addWidget(searchInput, 2);
    filters->addWidget(statusFilter);

    layout->addLayout(filters);

    appointmentTable = new QTableWidget(0, 7);
    appointmentTable->setHorizontalHeaderLabels({
        "Appointment ID", "Patient Name", "Doctor",
        "Department", "Date", "Time", "Status"
    });

    appointmentTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);
    appointmentTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    appointmentTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    layout->addWidget(appointmentTable);

    auto *actions = new QHBoxLayout();

    auto *addBtn = new QPushButton("Book Appointment");
    auto *cancelBtn = new QPushButton("Cancel Appointment");
    auto *completeBtn = new QPushButton("Mark Completed");
    auto *nextBtn = new QPushButton("Call Next Patient");
    auto *refreshBtn = new QPushButton("Refresh");

    actions->addWidget(addBtn);
    actions->addWidget(cancelBtn);
    actions->addWidget(completeBtn);
    actions->addWidget(nextBtn);
    actions->addWidget(refreshBtn);

    layout->addLayout(actions);

    auto *queueBox = new QGroupBox("OPD Queue Overview");
    auto *queueLayout = new QGridLayout(queueBox);

    queueLayout->addWidget(new QLabel("Current Queue: 12 Patients"), 0, 0);
    queueLayout->addWidget(new QLabel("Average Waiting Time: 25 Minutes"), 0, 1);
    queueLayout->addWidget(new QLabel("Available Doctors: 8"), 1, 0);
    queueLayout->addWidget(new QLabel("Next Token: OPD-013"), 1, 1);

    layout->addWidget(queueBox);

    connect(addBtn, &QPushButton::clicked,
            this, [this]() { addAppointment(); });

    connect(cancelBtn, &QPushButton::clicked,
            this, [this]() { cancelAppointment(); });

    connect(completeBtn, &QPushButton::clicked, this, [this]() {
        int row = appointmentTable->currentRow();

        if (row < 0) {
            QMessageBox::warning(this, "Appointment",
                                 "Select an appointment first.");
            return;
        }

        appointmentTable->item(row, 6)->setText("Completed");
    });

    connect(nextBtn, &QPushButton::clicked, this, [this]() {
        for (int row = 0; row < appointmentTable->rowCount(); ++row) {
            if (appointmentTable->item(row, 6)->text() == "Waiting") {
                appointmentTable->selectRow(row);
                QMessageBox::information(
                    this, "OPD Queue",
                    "Next waiting patient selected.");
                return;
            }
        }

        QMessageBox::information(
            this, "OPD Queue", "No waiting patients.");
    });

    connect(refreshBtn, &QPushButton::clicked, this, [this]() {
        searchInput->clear();
        statusFilter->setCurrentIndex(0);
    });

    connect(searchInput, &QLineEdit::textChanged, this,
            [this](const QString &text) {
        for (int row = 0; row < appointmentTable->rowCount(); ++row) {
            bool match = false;

            for (int col = 0; col < 3; ++col) {
                auto *cell = appointmentTable->item(row, col);

                if (cell && cell->text().contains(
                                text, Qt::CaseInsensitive)) {
                    match = true;
                    break;
                }
            }

            appointmentTable->setRowHidden(row, !match);
        }
    });

    connect(statusFilter, &QComboBox::currentTextChanged, this,
            [this](const QString &status) {
        for (int row = 0; row < appointmentTable->rowCount(); ++row) {
            auto *cell = appointmentTable->item(row, 6);

            appointmentTable->setRowHidden(
                row, status != "All Status" &&
                     (!cell || cell->text() != status));
        }
    });
}

void AppointmentsScreen::addAppointment()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Book Appointment");
    dialog.setMinimumWidth(350);

    QFormLayout form(&dialog);

    QLineEdit patient, doctor, department;
    QDateEdit date;
    QTimeEdit time;

    date.setCalendarPopup(true);
    date.setDate(QDate::currentDate());
    time.setTime(QTime::currentTime());

    form.addRow("Patient Name:", &patient);
    form.addRow("Doctor Name:", &doctor);
    form.addRow("Department:", &department);
    form.addRow("Appointment Date:", &date);
    form.addRow("Appointment Time:", &time);

    QDialogButtonBox buttons(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

    form.addRow(&buttons);

    connect(&buttons, &QDialogButtonBox::accepted,
            &dialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected,
            &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted)
        return;

    int row = appointmentTable->rowCount();
    appointmentTable->insertRow(row);

    QStringList values = {
        QString("A%1").arg(row + 1, 3, 10, QChar('0')),
        patient.text(),
        doctor.text(),
        department.text(),
        date.date().toString("dd MMM yyyy"),
        time.time().toString("hh:mm AP"),
        "Scheduled"
    };

    for (int col = 0; col < values.size(); ++col) {
        appointmentTable->setItem(
            row, col, new QTableWidgetItem(values[col]));
    }
}

void AppointmentsScreen::cancelAppointment()
{
    int row = appointmentTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(this, "Cancel Appointment",
                             "Select an appointment first.");
        return;
    }

    appointmentTable->item(row, 6)->setText("Cancelled");
}
