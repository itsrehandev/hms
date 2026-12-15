#include "StaffScreen.h"
#include "OpsCommon.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

static const QStringList kDesignations = {"Nurse", "Receptionist", "Lab Technician", "Cashier",
                                          "Security Guard", "Ward Staff", "Parking Attendant"};
static const QStringList kDepartments  = {"Emergency", "OPD", "Laboratory", "Billing", "Security",
                                          "Wards", "Parking", "Administration"};
static const QStringList kShifts       = {"Morning", "Evening", "Night"};

// =====================================================================
//  StaffDialog  (Add / Edit popup)
// =====================================================================
StaffDialog::StaffDialog(QWidget *parent, bool editMode) : QDialog(parent)
{
    setWindowTitle(editMode ? "Edit Staff Member" : "Add Staff Member");
    setModal(true);
    setMinimumWidth(400);

    m_name = new QLineEdit(this);
    m_name->setPlaceholderText("e.g. Ayesha Khan");

    m_cnic = new QLineEdit(this);
    m_cnic->setInputMask("00000-0000000-0;_");   // 13-digit Pakistani CNIC

    m_designation = new QComboBox(this);
    m_designation->addItems(kDesignations);
    m_department = new QComboBox(this);
    m_department->addItems(kDepartments);
    m_shift = new QComboBox(this);
    m_shift->addItems(kShifts);

    m_phone = new QLineEdit(this);
    m_phone->setInputMask("0000-0000000;_");     // e.g. 0300-1234567

    m_salary = new QSpinBox(this);
    m_salary->setRange(0, 10000000);
    m_salary->setSingleStep(1000);
    m_salary->setPrefix("Rs ");
    m_salary->setGroupSeparatorShown(true);
    m_salary->setValue(30000);

    m_hireDate = new QDateEdit(QDate::currentDate(), this);
    m_hireDate->setCalendarPopup(true);
    m_hireDate->setDisplayFormat("dd MMM yyyy");

    auto *form = new QFormLayout;
    form->addRow("Full Name *", m_name);
    form->addRow("CNIC *", m_cnic);
    form->addRow("Designation", m_designation);
    form->addRow("Department", m_department);
    form->addRow("Shift", m_shift);
    form->addRow("Phone *", m_phone);
    form->addRow("Salary", m_salary);
    form->addRow("Hire Date", m_hireDate);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &StaffDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *lay = new QVBoxLayout(this);
    lay->addLayout(form);
    lay->addWidget(buttons);
}

void StaffDialog::setData(const Data &d)
{
    m_name->setText(d.name);
    m_cnic->setText(d.cnic);
    m_designation->setCurrentText(d.designation);
    m_department->setCurrentText(d.department);
    m_shift->setCurrentText(d.shift);
    m_phone->setText(d.phone);
    m_salary->setValue(d.salary);
    m_hireDate->setDate(d.hireDate);
}

StaffDialog::Data StaffDialog::data() const
{
    Data d;
    d.name = m_name->text().trimmed();
    d.cnic = m_cnic->text();
    d.designation = m_designation->currentText();
    d.department = m_department->currentText();
    d.shift = m_shift->currentText();
    d.phone = m_phone->text();
    d.salary = m_salary->value();
    d.hireDate = m_hireDate->date();
    return d;
}

void StaffDialog::accept()
{
    if (m_name->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Missing information", "Please enter the full name.");
        m_name->setFocus();
        return;
    }
    if (!m_cnic->hasAcceptableInput()) {
        QMessageBox::warning(this, "Invalid CNIC", "Please enter the complete 13-digit CNIC.");
        m_cnic->setFocus();
        return;
    }
    if (!m_phone->hasAcceptableInput()) {
        QMessageBox::warning(this, "Invalid phone", "Please enter a complete phone number.");
        m_phone->setFocus();
        return;
    }
    QDialog::accept();
}

// =====================================================================
//  StaffScreen
// =====================================================================
StaffScreen::StaffScreen(QWidget *parent) : QWidget(parent)
{
    setObjectName("staffRoot");
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("#staffRoot{background:#F4F8FC;}"
                  "QLineEdit,QComboBox{padding:6px;border:1px solid #90A4AE;border-radius:4px;"
                  "background:white;color:#263238;}");

    // ---- search + filters ----
    m_search = new QLineEdit(this);
    m_search->setPlaceholderText("Search by Name, Staff ID or CNIC...");
    m_search->setClearButtonEnabled(true);

    m_roleFilter = new QComboBox(this);
    m_roleFilter->addItem("All Roles");
    m_roleFilter->addItems(kDesignations);
    m_shiftFilter = new QComboBox(this);
    m_shiftFilter->addItem("All Shifts");
    m_shiftFilter->addItems(kShifts);

    auto *filters = new QHBoxLayout;
    filters->addWidget(m_search, 1);
    filters->addWidget(new QLabel("Role:", this));
    filters->addWidget(m_roleFilter);
    filters->addWidget(new QLabel("Shift:", this));
    filters->addWidget(m_shiftFilter);

    // ---- table ----
    m_table = new QTableWidget(this);
    OpsUi::setupTable(m_table, {"Staff ID", "Name", "Role", "Department", "Shift", "Phone",
                                "Salary", "Status", "CNIC", "Hire Date"});
    m_table->setColumnHidden(Cnic, true);       // used for searching only
    m_table->setColumnHidden(HireDate, true);   // used by the Edit form
    m_table->setSortingEnabled(false);

    // ---- buttons ----
    auto *addBtn = new QPushButton("＋ Add Staff", this);
    OpsUi::styleSuccess(addBtn);
    m_editBtn = new QPushButton("Edit", this);
    OpsUi::stylePrimary(m_editBtn);
    m_deleteBtn = new QPushButton("Delete", this);
    OpsUi::styleDanger(m_deleteBtn);
    m_shiftBtn = new QPushButton("Change Shift", this);
    OpsUi::styleSecondary(m_shiftBtn);
    m_statusBtn = new QPushButton("Mark Active / Inactive", this);
    OpsUi::styleSecondary(m_statusBtn);

    auto *btns = new QHBoxLayout;
    btns->addWidget(addBtn);
    btns->addWidget(m_editBtn);
    btns->addWidget(m_deleteBtn);
    btns->addStretch();
    btns->addWidget(m_shiftBtn);
    btns->addWidget(m_statusBtn);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(22, 18, 22, 18);
    root->setSpacing(12);
    root->addWidget(OpsUi::makeTitle("Staff Management", this));
    root->addLayout(filters);
    root->addWidget(m_table, 1);
    root->addLayout(btns);

    // ---- connections ----
    connect(m_search, &QLineEdit::textChanged, this, &StaffScreen::applyFilters);
    connect(m_roleFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &StaffScreen::applyFilters);
    connect(m_shiftFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &StaffScreen::applyFilters);
    connect(addBtn, &QPushButton::clicked, this, &StaffScreen::onAdd);
    connect(m_editBtn, &QPushButton::clicked, this, &StaffScreen::onEdit);
    connect(m_deleteBtn, &QPushButton::clicked, this, &StaffScreen::onDelete);
    connect(m_shiftBtn, &QPushButton::clicked, this, &StaffScreen::onChangeShift);
    connect(m_statusBtn, &QPushButton::clicked, this, &StaffScreen::onToggleStatus);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &StaffScreen::updateButtons);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this]() { onEdit(); });

    loadDummyData();
    updateButtons();
}

QString StaffScreen::nextId() { return QString("S-%1").arg(++m_idCounter); }

int StaffScreen::currentRow() const { return m_table->currentRow(); }

void StaffScreen::updateButtons()
{
    const bool has = m_table->currentRow() >= 0 && m_table->selectedItems().size() > 0;
    m_editBtn->setEnabled(has);
    m_deleteBtn->setEnabled(has);
    m_shiftBtn->setEnabled(has);
    m_statusBtn->setEnabled(has);
}

void StaffScreen::fillRow(int row, const QString &id, const StaffDialog::Data &d,
                          const QString &status)
{
    const QStringList cells = {id, d.name, d.designation, d.department, d.shift, d.phone,
                               OpsUi::money(d.salary), status, d.cnic,
                               d.hireDate.toString(Qt::ISODate)};
    for (int c = 0; c < cells.size(); ++c) {
        auto *it = m_table->item(row, c);
        if (!it) { it = new QTableWidgetItem; m_table->setItem(row, c, it); }
        it->setText(cells[c]);
    }
    OpsUi::colorStatus(m_table->item(row, Status));
}

void StaffScreen::applyFilters()
{
    const QString text = m_search->text().trimmed();
    const QString role = m_roleFilter->currentIndex() == 0 ? QString() : m_roleFilter->currentText();
    const QString shift = m_shiftFilter->currentIndex() == 0 ? QString() : m_shiftFilter->currentText();

    for (int r = 0; r < m_table->rowCount(); ++r) {
        bool show = true;
        if (!text.isEmpty()) {
            show = m_table->item(r, Id)->text().contains(text, Qt::CaseInsensitive)
                || m_table->item(r, Name)->text().contains(text, Qt::CaseInsensitive)
                || m_table->item(r, Cnic)->text().contains(text, Qt::CaseInsensitive);
        }
        if (show && !role.isEmpty())  show = m_table->item(r, Role)->text() == role;
        if (show && !shift.isEmpty()) show = m_table->item(r, Shift)->text() == shift;
        m_table->setRowHidden(r, !show);
    }
}

void StaffScreen::onAdd()
{
    StaffDialog dlg(this, false);
    if (dlg.exec() != QDialog::Accepted) return;

    // PLACEHOLDER: only adds to the table. TODO (backend phase): INSERT into Staff table.
    const int row = m_table->rowCount();
    m_table->insertRow(row);
    fillRow(row, nextId(), dlg.data(), "Active");
    applyFilters();
}

void StaffScreen::onEdit()
{
    const int row = currentRow();
    if (row < 0) return;

    StaffDialog::Data d;
    d.name = m_table->item(row, Name)->text();
    d.cnic = m_table->item(row, Cnic)->text();
    d.designation = m_table->item(row, Role)->text();
    d.department = m_table->item(row, Department)->text();
    d.shift = m_table->item(row, Shift)->text();
    d.phone = m_table->item(row, Phone)->text();
    d.salary = static_cast<int>(OpsUi::toNumber(m_table->item(row, Salary)->text()));
    d.hireDate = QDate::fromString(m_table->item(row, HireDate)->text(), Qt::ISODate);

    StaffDialog dlg(this, true);
    dlg.setData(d);
    if (dlg.exec() != QDialog::Accepted) return;

    // PLACEHOLDER: TODO (backend phase): UPDATE Staff row.
    fillRow(row, m_table->item(row, Id)->text(), dlg.data(), m_table->item(row, Status)->text());
    applyFilters();
}

void StaffScreen::onDelete()
{
    const int row = currentRow();
    if (row < 0) return;
    const QString name = m_table->item(row, Name)->text();
    const auto answer = QMessageBox::question(this, "Delete staff record",
        QString("Are you sure you want to delete %1?\nThis cannot be undone.").arg(name));
    if (answer != QMessageBox::Yes) return;

    // PLACEHOLDER: TODO (backend phase): DELETE from Staff table.
    m_table->removeRow(row);
    updateButtons();
}

void StaffScreen::onChangeShift()
{
    const int row = currentRow();
    if (row < 0) return;
    bool ok = false;
    const QString current = m_table->item(row, Shift)->text();
    const QString shift = QInputDialog::getItem(this, "Change Shift",
        QString("New shift for %1:").arg(m_table->item(row, Name)->text()),
        kShifts, kShifts.indexOf(current), false, &ok);
    if (!ok) return;
    m_table->item(row, Shift)->setText(shift);   // TODO (backend phase): UPDATE shift
    applyFilters();
}

void StaffScreen::onToggleStatus()
{
    const int row = currentRow();
    if (row < 0) return;
    auto *it = m_table->item(row, Status);
    it->setText(it->text() == "Active" ? "Inactive" : "Active");   // TODO (backend): UPDATE status
    OpsUi::colorStatus(it);
}

void StaffScreen::loadDummyData()
{
    // PLACEHOLDER sample rows so the screen looks real in the demo.
    struct Row { const char *name, *cnic, *role, *dept, *shift, *phone; int salary; const char *status; };
    const Row rows[] = {
        {"Ayesha Khan",   "35202-1234567-2", "Nurse",             "Emergency",      "Morning", "0300-1234567", 55000, "Active"},
        {"Bilal Ahmed",   "35201-7654321-1", "Receptionist",      "OPD",            "Morning", "0321-7654321", 40000, "Active"},
        {"Sana Malik",    "35202-1111111-4", "Lab Technician",    "Laboratory",     "Evening", "0333-1111111", 60000, "Active"},
        {"Usman Ali",     "35201-2222222-5", "Cashier",           "Billing",        "Morning", "0345-2222222", 45000, "Active"},
        {"Imran Shah",    "35202-3333333-7", "Security Guard",    "Security",       "Night",   "0301-3333333", 35000, "Active"},
        {"Hina Raza",     "35201-4444444-8", "Ward Staff",        "Wards",          "Evening", "0312-4444444", 32000, "Inactive"},
        {"Kamran Yousaf", "35202-5555555-9", "Parking Attendant", "Parking",        "Morning", "0322-5555555", 30000, "Active"},
        {"Nida Farooq",   "35201-6666666-3", "Nurse",             "Wards",          "Night",   "0334-6666666", 54000, "Active"},
    };
    for (const auto &r : rows) {
        StaffDialog::Data d;
        d.name = r.name; d.cnic = r.cnic; d.designation = r.role; d.department = r.dept;
        d.shift = r.shift; d.phone = r.phone; d.salary = r.salary;
        d.hireDate = QDate(2023, 1, 15);
        const int row = m_table->rowCount();
        m_table->insertRow(row);
        fillRow(row, nextId(), d, r.status);
    }
}
