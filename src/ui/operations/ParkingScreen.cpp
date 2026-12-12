#include "ParkingScreen.h"
#include "OpsCommon.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <cmath>

static const char *kFree = "Free";
static const char *kOccupied = "Occupied";
static const char *kReserved = "Reserved";

// =====================================================================
//  ParkingCheckoutDialog
// =====================================================================
ParkingCheckoutDialog::ParkingCheckoutDialog(const QString &plate, const QString &slot,
                                             const QDateTime &entry, const QDateTime &exit,
                                             const QString &duration, const QString &fee,
                                             QWidget *parent) : QDialog(parent)
{
    setWindowTitle("Parking Check-Out");
    setModal(true);
    setMinimumWidth(360);

    auto *feeLabel = new QLabel(fee, this);
    feeLabel->setStyleSheet("font-size:20px;font-weight:bold;color:#C62828;");

    auto *form = new QFormLayout;
    form->addRow("Plate Number", new QLabel("<b>" + plate + "</b>", this));
    form->addRow("Slot", new QLabel(slot, this));
    form->addRow("Entry Time", new QLabel(entry.toString("dd MMM yyyy, hh:mm AP"), this));
    form->addRow("Exit Time", new QLabel(exit.toString("dd MMM yyyy, hh:mm AP"), this));
    form->addRow("Total Duration", new QLabel(duration, this));
    form->addRow("Parking Fee", feeLabel);

    auto *buttons = new QDialogButtonBox(this);
    auto *ok = buttons->addButton("Confirm Payment", QDialogButtonBox::AcceptRole);
    buttons->addButton(QDialogButtonBox::Cancel);
    OpsUi::styleSuccess(ok);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *lay = new QVBoxLayout(this);
    lay->addLayout(form);
    lay->addWidget(buttons);
}

// =====================================================================
//  ParkingScreen
// =====================================================================
ParkingScreen::ParkingScreen(QWidget *parent) : QWidget(parent)
{
    setObjectName("parkRoot");
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("#parkRoot{background:#F4F8FC;}"
                  "QLineEdit,QComboBox{padding:6px;border:1px solid #90A4AE;border-radius:4px;"
                  "background:white;color:#263238;}"
                  "QGroupBox{font-weight:bold;color:#0D47A1;border:1px solid #CFD8DC;"
                  "border-radius:6px;margin-top:10px;background:white;}"
                  "QGroupBox::title{subcontrol-origin:margin;left:12px;padding:0 4px;}");

    // ---- top row: check-in | check-out ----
    auto *top = new QHBoxLayout;
    top->setSpacing(14);
    top->addWidget(buildCheckInBox(), 3);
    top->addWidget(buildCheckOutBox(), 2);

    // ---- table of parked vehicles ----
    auto *tableBox = new QGroupBox("Currently Parked Vehicles", this);
    m_table = new QTableWidget(tableBox);
    OpsUi::setupTable(m_table, {"Ticket ID", "Slot", "Plate Number", "Vehicle Type", "Entry Time",
                                "Duration", "Est. Fee"});
    {   // size columns to their content so nothing is clipped or wrapped
        auto *h = m_table->horizontalHeader();
        for (int c = 0; c < ColCount; ++c) h->setSectionResizeMode(c, QHeaderView::ResizeToContents);
        h->setSectionResizeMode(Entry, QHeaderView::Stretch);
        m_table->setWordWrap(false);
    }
    m_outBtn = new QPushButton("Check Out Selected", tableBox);
    OpsUi::stylePrimary(m_outBtn);
    m_printBtn = new QPushButton("Print Parking Receipt", tableBox);
    OpsUi::styleSecondary(m_printBtn);
    auto *histBtn = new QPushButton("View Parking History", tableBox);
    OpsUi::styleSecondary(histBtn);

    auto *btns = new QHBoxLayout;
    btns->addWidget(m_outBtn);
    btns->addWidget(m_printBtn);
    btns->addStretch();
    btns->addWidget(histBtn);
    auto *tl = new QVBoxLayout(tableBox);
    tl->addWidget(m_table);
    tl->addLayout(btns);

    // ---- bottom: slots (left) | table (right) ----
    auto *bottom = new QHBoxLayout;
    bottom->setSpacing(14);
    bottom->addWidget(buildSlotView(), 3);
    bottom->addWidget(tableBox, 5);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(22, 18, 22, 18);
    root->setSpacing(12);
    root->addWidget(OpsUi::makeTitle("Parking Management", this));
    root->addLayout(top);
    root->addLayout(bottom, 1);

    connect(m_outBtn, &QPushButton::clicked, this, &ParkingScreen::onCheckOutSelected);
    connect(m_printBtn, &QPushButton::clicked, this, &ParkingScreen::onPrintReceipt);
    connect(histBtn, &QPushButton::clicked, this, &ParkingScreen::onViewHistory);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &ParkingScreen::updateButtons);

    m_timer = new QTimer(this);
    m_timer->setInterval(30000);   // keep Duration / Est. Fee fresh
    connect(m_timer, &QTimer::timeout, this, &ParkingScreen::refreshDurations);
    m_timer->start();

    loadDummyData();
    updateButtons();
}

// ---------------------------------------------------------------- UI builders
QWidget *ParkingScreen::buildCheckInBox()
{
    auto *box = new QGroupBox("Quick Check-In", this);
    m_plateIn = new QLineEdit(box);
    m_plateIn->setPlaceholderText("Plate number (e.g. LEA-1234)");
    m_typeIn = new QComboBox(box);
    m_typeIn->addItems({"Car", "Bike", "Ambulance"});
    m_zoneIn = new QComboBox(box);
    m_zoneIn->addItems({"Auto-Assign", "Staff", "Visitors", "Emergency"});
    auto *btn = new QPushButton("Check-In", box);
    OpsUi::styleSuccess(btn);

    auto *row = new QHBoxLayout(box);
    row->addWidget(m_plateIn, 2);
    row->addWidget(m_typeIn, 1);
    row->addWidget(m_zoneIn, 1);
    row->addWidget(btn);

    connect(btn, &QPushButton::clicked, this, &ParkingScreen::onCheckIn);
    connect(m_plateIn, &QLineEdit::returnPressed, this, &ParkingScreen::onCheckIn);
    return box;
}

QWidget *ParkingScreen::buildCheckOutBox()
{
    auto *box = new QGroupBox("Quick Check-Out", this);
    m_plateOut = new QLineEdit(box);
    m_plateOut->setPlaceholderText("Plate number or Ticket number");
    auto *btn = new QPushButton("Calculate && Check-Out", box);
    OpsUi::stylePrimary(btn);

    auto *row = new QHBoxLayout(box);
    row->addWidget(m_plateOut, 1);
    row->addWidget(btn);

    connect(btn, &QPushButton::clicked, this, &ParkingScreen::onQuickCheckOut);
    connect(m_plateOut, &QLineEdit::returnPressed, this, &ParkingScreen::onQuickCheckOut);
    return box;
}

QWidget *ParkingScreen::buildSlotView()
{
    auto *box = new QGroupBox("Parking Slots", this);
    auto *lay = new QVBoxLayout(box);

    // legend
    auto *legend = new QHBoxLayout;
    auto chip = [box](const QString &text, const QString &color) {
        auto *l = new QLabel("  " + text + "  ", box);
        l->setStyleSheet(QString("background:%1;color:white;border-radius:3px;font-weight:bold;")
                             .arg(color));
        return l;
    };
    legend->addWidget(chip("Free", "#2E7D32"));
    legend->addWidget(chip("Occupied", "#C62828"));
    legend->addWidget(chip("Reserved", "#EF6C00"));
    legend->addStretch();
    lay->addLayout(legend);

    struct Zone { QString name, prefix; int count; QStringList reserved; };
    const QList<Zone> zones = {{"Staff", "S", 10, {"S-01", "S-02"}},
                               {"Visitors", "V", 15, {}},
                               {"Emergency", "E", 6, {"E-01"}}};
    for (const auto &z : zones) {
        auto *title = new QLabel(z.name + " Zone", box);
        title->setStyleSheet("font-weight:bold;color:#263238;margin-top:4px;");
        lay->addWidget(title);
        auto *grid = new QGridLayout;
        grid->setSpacing(5);
        addSlots(grid, z.prefix, z.name, z.count, 5, z.reserved);
        lay->addLayout(grid);
    }
    lay->addStretch();
    return box;
}

void ParkingScreen::addSlots(QGridLayout *grid, const QString &prefix, const QString &zone,
                             int count, int perRow, const QStringList &reserved)
{
    for (int i = 1; i <= count; ++i) {
        const QString id = QString("%1-%2").arg(prefix).arg(i, 2, 10, QChar('0'));
        auto *b = new QPushButton(id);
        b->setMinimumSize(44, 30);
        b->setCursor(Qt::PointingHandCursor);
        m_slotButtons[id] = b;
        m_slotZone[id] = zone;
        setSlotState(id, reserved.contains(id) ? kReserved : kFree);
        grid->addWidget(b, (i - 1) / perRow, (i - 1) % perRow);

        // clicking an occupied slot selects that vehicle in the table
        connect(b, &QPushButton::clicked, this, [this, id]() {
            for (int r = 0; r < m_table->rowCount(); ++r)
                if (m_table->item(r, Slot)->text() == id) { m_table->selectRow(r); return; }
        });
    }
}

void ParkingScreen::setSlotState(const QString &slotId, const QString &state)
{
    QPushButton *b = m_slotButtons.value(slotId);
    if (!b) return;
    const QString color = state == kFree ? "#2E7D32" : (state == kOccupied ? "#C62828" : "#EF6C00");
    b->setProperty("state", state);
    b->setToolTip(slotId + " - " + state);
    b->setStyleSheet(QString("QPushButton{background:%1;color:white;border:none;border-radius:4px;"
                             "font-weight:bold;}QPushButton:hover{border:2px solid #263238;}")
                         .arg(color));
}

// ---------------------------------------------------------------- logic helpers
int ParkingScreen::freeSlotCount() const
{
    int n = 0;
    for (auto *b : m_slotButtons)
        if (b->property("state").toString() == kFree) ++n;
    return n;
}

QString ParkingScreen::findFreeSlot(const QString &zone) const
{
    for (auto it = m_slotButtons.constBegin(); it != m_slotButtons.constEnd(); ++it)
        if (m_slotZone.value(it.key()) == zone && it.value()->property("state").toString() == kFree)
            return it.key();
    return QString();
}

int ParkingScreen::findRow(const QString &key) const
{
    const QString k = key.trimmed();
    for (int r = 0; r < m_table->rowCount(); ++r)
        if (m_table->item(r, Plate)->text().compare(k, Qt::CaseInsensitive) == 0
            || m_table->item(r, Ticket)->text().compare(k, Qt::CaseInsensitive) == 0)
            return r;
    return -1;
}

double ParkingScreen::hourlyRate(const QString &type)
{
    if (type == "Ambulance") return 0;
    if (type == "Bike") return 20;
    return 50;   // Car
}

double ParkingScreen::calcFee(const QString &type, const QDateTime &entry, const QDateTime &exit)
{
    const qint64 mins = qMax<qint64>(1, entry.secsTo(exit) / 60);
    const int hours = qMax(1, static_cast<int>(std::ceil(mins / 60.0)));
    return hours * hourlyRate(type);
}

QString ParkingScreen::durationText(const QDateTime &entry, const QDateTime &exit)
{
    const qint64 mins = qMax<qint64>(0, entry.secsTo(exit) / 60);
    return QString("%1 h %2 min").arg(mins / 60).arg(mins % 60);
}

void ParkingScreen::addVehicleRow(const QString &ticket, const QString &slot, const QString &plate,
                                  const QString &type, const QDateTime &entry)
{
    const int r = OpsUi::addRow(m_table, {ticket, slot, plate, type,
                                          entry.toString("dd MMM, hh:mm AP"), "", ""});
    m_table->item(r, Entry)->setData(Qt::UserRole, entry);
    refreshDurations();
}

void ParkingScreen::refreshDurations()
{
    const QDateTime now = QDateTime::currentDateTime();
    for (int r = 0; r < m_table->rowCount(); ++r) {
        const QDateTime entry = m_table->item(r, Entry)->data(Qt::UserRole).toDateTime();
        m_table->item(r, Duration)->setText(durationText(entry, now));
        m_table->item(r, Fee)->setText(OpsUi::money(calcFee(m_table->item(r, Type)->text(), entry, now)));
    }
}

void ParkingScreen::updateButtons()
{
    const bool has = m_table->currentRow() >= 0 && !m_table->selectedItems().isEmpty();
    m_outBtn->setEnabled(has);
    m_printBtn->setEnabled(has);
}

// ---------------------------------------------------------------- actions
void ParkingScreen::onCheckIn()
{
    const QString plate = m_plateIn->text().trimmed().toUpper();
    if (plate.isEmpty()) {
        QMessageBox::warning(this, "Check-In", "Please enter the vehicle plate number.");
        m_plateIn->setFocus();
        return;
    }
    if (findRow(plate) >= 0) {
        QMessageBox::warning(this, "Check-In", plate + " is already parked.");
        return;
    }

    const QString type = m_typeIn->currentText();
    QString slot;
    if (m_zoneIn->currentText() == "Auto-Assign") {
        // PLACEHOLDER rule: ambulances -> Emergency zone, others -> Visitors, then anywhere.
        slot = findFreeSlot(type == "Ambulance" ? "Emergency" : "Visitors");
        for (const QString &z : {"Staff", "Visitors", "Emergency"})
            if (slot.isEmpty()) slot = findFreeSlot(z);
    } else {
        slot = findFreeSlot(m_zoneIn->currentText());
    }
    if (slot.isEmpty()) {
        QMessageBox::warning(this, "No free slot", "No free slot available in the selected zone.");
        return;
    }

    // PLACEHOLDER: TODO (backend phase): INSERT parking ticket into database.
    const QString ticket = QString("T-%1").arg(++m_ticketCounter);
    setSlotState(slot, kOccupied);
    addVehicleRow(ticket, slot, plate, type, QDateTime::currentDateTime());
    m_plateIn->clear();
    QMessageBox::information(this, "Checked In",
                             QString("%1 checked in.\nTicket: %2   Slot: %3").arg(plate, ticket, slot));
}

void ParkingScreen::onQuickCheckOut()
{
    const QString key = m_plateOut->text().trimmed();
    if (key.isEmpty()) {
        QMessageBox::warning(this, "Check-Out", "Enter a plate number or ticket number.");
        return;
    }
    const int row = findRow(key);
    if (row < 0) {
        QMessageBox::warning(this, "Not found", "No parked vehicle matches \"" + key + "\".");
        return;
    }
    openCheckout(row);
}

void ParkingScreen::onCheckOutSelected()
{
    if (m_table->currentRow() >= 0) openCheckout(m_table->currentRow());
}

void ParkingScreen::openCheckout(int row)
{
    const QString ticket = m_table->item(row, Ticket)->text();
    const QString slot = m_table->item(row, Slot)->text();
    const QString plate = m_table->item(row, Plate)->text();
    const QString type = m_table->item(row, Type)->text();
    const QDateTime entry = m_table->item(row, Entry)->data(Qt::UserRole).toDateTime();
    const QDateTime exit = QDateTime::currentDateTime();
    const QString duration = durationText(entry, exit);
    const QString fee = OpsUi::money(calcFee(type, entry, exit));

    ParkingCheckoutDialog dlg(plate, slot, entry, exit, duration, fee, this);
    if (dlg.exec() != QDialog::Accepted) return;

    // PLACEHOLDER: TODO (backend phase): UPDATE ticket exit time + INSERT parking payment.
    m_history.prepend({ticket, plate, slot, entry.toString("dd MMM, hh:mm AP"),
                       exit.toString("dd MMM, hh:mm AP"), duration, fee});
    setSlotState(slot, kFree);
    m_table->removeRow(row);
    m_plateOut->clear();
    updateButtons();
}

void ParkingScreen::onPrintReceipt()
{
    const int r = m_table->currentRow();
    if (r < 0) return;
    auto t = [this, r](int c) { return m_table->item(r, c)->text(); };
    const QString html = QString(
        "<div style='font-family:sans-serif;'>"
        "<h2 style='text-align:center;color:#0D47A1;'>Hospital Management System</h2>"
        "<h3 style='text-align:center;'>PARKING RECEIPT</h3><hr>"
        "<table width='100%' cellpadding='5'>"
        "<tr><td><b>Ticket:</b></td><td>%1</td></tr>"
        "<tr><td><b>Plate Number:</b></td><td>%2</td></tr>"
        "<tr><td><b>Vehicle Type:</b></td><td>%3</td></tr>"
        "<tr><td><b>Slot:</b></td><td>%4</td></tr>"
        "<tr><td><b>Entry Time:</b></td><td>%5</td></tr>"
        "<tr><td><b>Duration so far:</b></td><td>%6</td></tr>"
        "<tr><td><b>Estimated Fee:</b></td><td><b>%7</b></td></tr></table><hr>"
        "<p style='text-align:center;color:gray;'>Final fee is calculated at check-out.</p></div>")
        .arg(t(Ticket), t(Plate), t(Type), t(Slot), t(Entry), t(Duration), t(Fee));
    OpsUi::showHtmlPreview(this, "Parking Receipt " + t(Ticket), html, t(Ticket) + ".pdf");
}

void ParkingScreen::onViewHistory()
{
    QDialog dlg(this);
    dlg.setWindowTitle("Parking History");
    dlg.resize(760, 380);
    auto *table = new QTableWidget(&dlg);
    OpsUi::setupTable(table, {"Ticket", "Plate", "Slot", "Entry", "Exit", "Duration", "Fee Paid"});
    for (const auto &row : m_history) OpsUi::addRow(table, row);
    auto *close = new QPushButton("Close", &dlg);
    OpsUi::styleSecondary(close);
    connect(close, &QPushButton::clicked, &dlg, &QDialog::accept);
    auto *lay = new QVBoxLayout(&dlg);
    lay->addWidget(table);
    lay->addWidget(close, 0, Qt::AlignRight);
    dlg.exec();   // TODO (backend phase): load past tickets from the database
}

void ParkingScreen::loadDummyData()
{
    // PLACEHOLDER sample vehicles & history for the demo.
    const QDateTime now = QDateTime::currentDateTime();
    struct V { const char *plate, *type, *slot; int minsAgo; };
    const V vehicles[] = {{"LEA-1234", "Car", "V-01", 190}, {"LHR-5521", "Car", "V-02", 75},
                          {"ABC-777", "Bike", "V-03", 320}, {"AMB-001", "Ambulance", "E-02", 45},
                          {"GRW-4410", "Car", "S-03", 410}};
    for (const auto &v : vehicles) {
        setSlotState(v.slot, kOccupied);
        addVehicleRow(QString("T-%1").arg(++m_ticketCounter), v.slot, v.plate, v.type,
                      now.addSecs(-v.minsAgo * 60));
    }
    m_history = {{"T-098", "LEC-9090", "V-07", "Yesterday, 02:10 PM", "Yesterday, 05:40 PM", "3 h 30 min", "Rs 200"},
                 {"T-097", "RWP-3321", "V-05", "Yesterday, 11:00 AM", "Yesterday, 12:15 PM", "1 h 15 min", "Rs 100"}};
}
