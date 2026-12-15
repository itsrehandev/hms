
#include "doctors_screen.h"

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
#include <QDialog>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QTabWidget>
#include <QInputDialog>
#include <QTableWidgetItem>
#include <QDoubleSpinBox>
#include <QSet>
#include <algorithm>

DoctorsScreen::DoctorsScreen(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void DoctorsScreen::setupUI()
{
    setStyleSheet(R"(
        QWidget { background: #f4f6f9; color: #263445; font-family: Arial; }
        QGroupBox { background: white; border: 1px solid #dce2e9;
                    border-radius: 8px; margin-top: 12px; padding: 12px; }
        QPushButton { background: #176b87; color: white; border: none;
                      padding: 9px 15px; border-radius: 5px; }
        QPushButton:hover { background: #12546b; }
        QLineEdit, QComboBox, QDoubleSpinBox {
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

    auto *title = new QLabel("Doctors & Departments");
    title->setStyleSheet(
        "font-size: 24px; font-weight: bold; color: #174b60;");
    mainLayout->addWidget(title);

    mainLayout->addWidget(new QLabel(
        "Manage doctor profiles, specializations, duty shifts and departments"));

    auto *summary = new QHBoxLayout();

    QStringList headings = {
        "Total Doctors", "Available", "On Leave", "Departments"
    };

    QStringList values = {"42", "35", "7", "8"};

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

    // DOCTORS TAB

    auto *doctorsTab = new QWidget();
    auto *doctorsLayout = new QVBoxLayout(doctorsTab);

    auto *filters = new QHBoxLayout();

    searchInput = new QLineEdit();
    searchInput->setPlaceholderText("Search doctor by name or ID...");

    departmentFilter = new QComboBox();
    departmentFilter->addItem("All Departments");

    sortFilter = new QComboBox();
    sortFilter->addItems({
        "Name A-Z",
        "Fee Low-High",
        "Experience High-Low"
    });

    filters->addWidget(searchInput, 2);
    filters->addWidget(departmentFilter);
    filters->addWidget(sortFilter);

    doctorsLayout->addLayout(filters);

    doctorTable = new QTableWidget(0, 8);
    doctorTable->setHorizontalHeaderLabels({
        "Doctor ID", "Name", "Specialization", "Department",
        "Consultation Fee", "Shift", "Availability", "Experience"
    });

    doctorTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::ResizeToContents);
    doctorTable->horizontalHeader()->setStretchLastSection(true);
    doctorTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    doctorTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    doctorsLayout->addWidget(doctorTable);

    auto *buttons = new QHBoxLayout();

    auto *addBtn = new QPushButton("Add Doctor");
    auto *editBtn = new QPushButton("Edit Doctor");
    auto *availabilityBtn = new QPushButton("Change Availability");
    auto *deleteBtn = new QPushButton("Delete Doctor");
    auto *departmentsBtn = new QPushButton("Manage Departments");

    buttons->addWidget(addBtn);
    buttons->addWidget(editBtn);
    buttons->addWidget(availabilityBtn);
    buttons->addWidget(deleteBtn);
    buttons->addWidget(departmentsBtn);

    doctorsLayout->addLayout(buttons);

    tabs->addTab(doctorsTab, "Doctors");

    // DEPARTMENTS TAB

    auto *departmentsTab = new QWidget();
    auto *departmentsLayout = new QVBoxLayout(departmentsTab);

    departmentsLayout->addWidget(
        new QLabel("Hospital departments and their assigned doctors"));

    departmentTable = new QTableWidget(0, 3);
    departmentTable->setHorizontalHeaderLabels({
        "Department ID", "Department Name", "Description"
    });

    departmentTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);
    departmentTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    departmentTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    departmentsLayout->addWidget(departmentTable);

    auto *departmentButtons = new QHBoxLayout();

    auto *addDepartmentBtn = new QPushButton("Add Department");
    auto *editDepartmentBtn = new QPushButton("Edit Department");
    auto *deleteDepartmentBtn = new QPushButton("Delete Department");

    departmentButtons->addWidget(addDepartmentBtn);
    departmentButtons->addWidget(editDepartmentBtn);
    departmentButtons->addWidget(deleteDepartmentBtn);

    departmentsLayout->addLayout(departmentButtons);

    tabs->addTab(departmentsTab, "Departments");

    mainLayout->addWidget(tabs);

    // INITIAL DEPARTMENTS

    QStringList departments = {
        "Cardiology", "Neurology", "Orthopedics", "Pediatrics",
        "Dermatology", "General Medicine", "Surgery", "Radiology"
    };

    QStringList descriptions = {
        "Heart and cardiovascular care",
        "Brain and nervous system care",
        "Bone and joint treatment",
        "Child healthcare",
        "Skin and hair treatment",
        "General medical services",
        "Surgical procedures",
        "Medical imaging and diagnostics"
    };

    for (int i = 0; i < departments.size(); ++i) {
        int row = departmentTable->rowCount();
        departmentTable->insertRow(row);

        departmentTable->setItem(
            row, 0, new QTableWidgetItem(
                QString("D%1").arg(i + 1, 3, 10, QChar('0'))));

        departmentTable->setItem(
            row, 1, new QTableWidgetItem(departments[i]));

        departmentTable->setItem(
            row, 2, new QTableWidgetItem(descriptions[i]));
    }

    refreshDepartmentFilter();

    // BUTTON CONNECTIONS

    connect(addBtn, &QPushButton::clicked,
            this, [this]() { addDoctor(); });

    connect(editBtn, &QPushButton::clicked,
            this, [this]() { editDoctor(); });

    connect(deleteBtn, &QPushButton::clicked,
            this, [this]() { deleteDoctor(); });

    connect(availabilityBtn, &QPushButton::clicked,
            this, [this]() { changeAvailability(); });

    connect(departmentsBtn, &QPushButton::clicked,
            tabs, [tabs]() { tabs->setCurrentIndex(1); });

    connect(addDepartmentBtn, &QPushButton::clicked,
            this, [this]() { addDepartment(); });

    connect(editDepartmentBtn, &QPushButton::clicked,
            this, [this]() { editDepartment(); });

    connect(deleteDepartmentBtn, &QPushButton::clicked,
            this, [this]() { deleteDepartment(); });

    connect(searchInput, &QLineEdit::textChanged,
            this, [this]() { applyFilters(); });

    connect(departmentFilter, &QComboBox::currentTextChanged,
            this, [this]() { applyFilters(); });

    connect(sortFilter, &QComboBox::currentTextChanged,
            this, [this]() { applyFilters(); });
}

void DoctorsScreen::refreshDepartmentFilter()
{
    QString selected = departmentFilter->currentText();

    departmentFilter->clear();
    departmentFilter->addItem("All Departments");

    for (int row = 0; row < departmentTable->rowCount(); ++row)
        departmentFilter->addItem(departmentTable->item(row, 1)->text());

    int index = departmentFilter->findText(selected);

    if (index >= 0)
        departmentFilter->setCurrentIndex(index);
}

void DoctorsScreen::applyFilters()
{
    QString search = searchInput->text();
    QString department = departmentFilter->currentText();

    for (int row = 0; row < doctorTable->rowCount(); ++row) {
        bool matchesSearch =
            doctorTable->item(row, 0)->text().contains(
                search, Qt::CaseInsensitive) ||
            doctorTable->item(row, 1)->text().contains(
                search, Qt::CaseInsensitive);

        bool matchesDepartment =
            department == "All Departments" ||
            doctorTable->item(row, 3)->text() == department;

        doctorTable->setRowHidden(
            row, !(matchesSearch && matchesDepartment));
    }

    QString sort = sortFilter->currentText();

    if (sort == "Name A-Z")
        doctorTable->sortItems(1, Qt::AscendingOrder);
    else if (sort == "Fee Low-High")
        doctorTable->sortItems(4, Qt::AscendingOrder);
    else if (sort == "Experience High-Low")
        doctorTable->sortItems(7, Qt::DescendingOrder);
}

void DoctorsScreen::addDoctor()
{
    QDialog dialog(this);
    dialog.setWindowTitle("Add Doctor");
    dialog.setMinimumWidth(380);

    QFormLayout form(&dialog);

    QLineEdit name, specialization, license, phone;
    QComboBox department, shift;
    QDoubleSpinBox fee;

    for (int i = 1; i < departmentFilter->count(); ++i)
        department.addItem(departmentFilter->itemText(i));

    shift.addItems({"Morning", "Evening", "Night"});

    fee.setRange(0, 1000000);
    fee.setPrefix("PKR ");

    form.addRow("Name:", &name);
    form.addRow("Specialization:", &specialization);
    form.addRow("Department:", &department);
    form.addRow("License No:", &license);
    form.addRow("Phone:", &phone);
    form.addRow("Consultation Fee:", &fee);
    form.addRow("Duty Shift:", &shift);

    QDialogButtonBox buttons(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

    form.addRow(&buttons);

    connect(&buttons, &QDialogButtonBox::accepted,
            &dialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected,
            &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted)
        return;

    int row = doctorTable->rowCount();
    doctorTable->insertRow(row);

    QStringList values = {
        QString("DR-%1").arg(row + 1, 3, 10, QChar('0')),
        name.text(),
        specialization.text(),
        department.currentText(),
        QString::number(fee.value(), 'f', 0),
        shift.currentText(),
        "Available",
        "0"
    };

    for (int col = 0; col < values.size(); ++col)
        doctorTable->setItem(
            row, col, new QTableWidgetItem(values[col]));

    applyFilters();
}

void DoctorsScreen::editDoctor()
{
    int row = doctorTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(this, "Edit Doctor",
                             "Select a doctor first.");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Edit Doctor");
    dialog.setMinimumWidth(380);

    QFormLayout form(&dialog);

    QLineEdit name, specialization, license, phone;
    QComboBox department, shift;
    QDoubleSpinBox fee;

    name.setText(doctorTable->item(row, 1)->text());
    specialization.setText(doctorTable->item(row, 2)->text());

    for (int i = 1; i < departmentFilter->count(); ++i)
        department.addItem(departmentFilter->itemText(i));

    department.setCurrentText(doctorTable->item(row, 3)->text());

    fee.setRange(0, 1000000);
    fee.setValue(doctorTable->item(row, 4)->text().toDouble());
    fee.setPrefix("PKR ");

    shift.addItems({"Morning", "Evening", "Night"});
    shift.setCurrentText(doctorTable->item(row, 5)->text());

    form.addRow("Name:", &name);
    form.addRow("Specialization:", &specialization);
    form.addRow("Department:", &department);
    form.addRow("License No:", &license);
    form.addRow("Phone:", &phone);
    form.addRow("Consultation Fee:", &fee);
    form.addRow("Duty Shift:", &shift);

    QDialogButtonBox buttons(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

    form.addRow(&buttons);

    connect(&buttons, &QDialogButtonBox::accepted,
            &dialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected,
            &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted)
        return;

    doctorTable->item(row, 1)->setText(name.text());
    doctorTable->item(row, 2)->setText(specialization.text());
    doctorTable->item(row, 3)->setText(department.currentText());
    doctorTable->item(row, 4)->setText(
        QString::number(fee.value(), 'f', 0));
    doctorTable->item(row, 5)->setText(shift.currentText());

    applyFilters();
}

void DoctorsScreen::deleteDoctor()
{
    int row = doctorTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(this, "Delete Doctor",
                             "Select a doctor first.");
        return;
    }

    doctorTable->removeRow(row);
}

void DoctorsScreen::changeAvailability()
{
    int row = doctorTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(this, "Availability",
                             "Select a doctor first.");
        return;
    }

    QString current = doctorTable->item(row, 6)->text();

    doctorTable->item(row, 6)->setText(
        current == "Available" ? "On Leave" : "Available");
}

void DoctorsScreen::manageDepartments()
{
    QMessageBox::information(
        this, "Departments",
        "Use the Departments tab to manage hospital departments.");
}

void DoctorsScreen::addDepartment()
{
    bool ok;
    QString name = QInputDialog::getText(
        this, "Add Department", "Department Name:",
        QLineEdit::Normal, "", &ok);

    if (!ok || name.trimmed().isEmpty())
        return;

    int row = departmentTable->rowCount();
    departmentTable->insertRow(row);

    departmentTable->setItem(
        row, 0, new QTableWidgetItem(
            QString("D%1").arg(row + 1, 3, 10, QChar('0'))));

    departmentTable->setItem(
        row, 1, new QTableWidgetItem(name.trimmed()));

    departmentTable->setItem(
        row, 2, new QTableWidgetItem("Hospital department"));

    refreshDepartmentFilter();
}

void DoctorsScreen::editDepartment()
{
    int row = departmentTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(this, "Edit Department",
                             "Select a department first.");
        return;
    }

    bool ok;
    QString name = QInputDialog::getText(
        this, "Edit Department", "Department Name:",
        QLineEdit::Normal,
        departmentTable->item(row, 1)->text(), &ok);

    if (ok && !name.trimmed().isEmpty()) {
        departmentTable->item(row, 1)->setText(name.trimmed());
        refreshDepartmentFilter();
    }
}

void DoctorsScreen::deleteDepartment()
{
    int row = departmentTable->currentRow();

    if (row < 0) {
        QMessageBox::warning(this, "Delete Department",
                             "Select a department first.");
        return;
    }

    QString name = departmentTable->item(row, 1)->text();

    for (int i = 0; i < doctorTable->rowCount(); ++i) {
        if (doctorTable->item(i, 3)->text() == name) {
            QMessageBox::warning(
                this, "Department In Use",
                "This department is assigned to a doctor. "
                "Reassign the doctor before deleting it.");
            return;
        }
    }

    departmentTable->removeRow(row);
    refreshDepartmentFilter();
}
