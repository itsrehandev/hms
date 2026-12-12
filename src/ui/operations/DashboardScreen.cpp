#include "DashboardScreen.h"
#include "OpsCommon.h"

#include <QDate>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTime>
#include <QVBoxLayout>

DashboardScreen::DashboardScreen(QWidget *parent) : QWidget(parent)
{
    setObjectName("dashRoot");
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("#dashRoot{background:#F4F8FC;}"
                  "QGroupBox{font-weight:bold;color:#0D47A1;border:1px solid #CFD8DC;"
                  "border-radius:6px;margin-top:10px;background:white;}"
                  "QGroupBox::title{subcontrol-origin:margin;left:12px;padding:0 4px;}");

    // ---------- Welcome header ----------
    m_welcome = new QLabel(this);
    m_welcome->setStyleSheet("font-size:22px;font-weight:bold;color:#0D47A1;");
    m_date = new QLabel(this);
    m_date->setStyleSheet("color:#546E7A;font-size:13px;");

    auto *refresh = new QPushButton("⟳  Refresh", this);
    OpsUi::stylePrimary(refresh);

    auto *titleCol = new QVBoxLayout;
    titleCol->addWidget(m_welcome);
    titleCol->addWidget(m_date);
    auto *header = new QHBoxLayout;
    header->addLayout(titleCol);
    header->addStretch();
    header->addWidget(refresh, 0, Qt::AlignTop);

    // ---------- 4 summary cards ----------
    auto *cards = new QHBoxLayout;
    cards->setSpacing(14);
    cards->addWidget(makeCard("Active Emergency Cases", "#C62828", m_cardEmergency));
    cards->addWidget(makeCard("Today's Appointments", "#1565C0", m_cardAppointments));
    cards->addWidget(makeCard("Available Parking Slots", "#2E7D32", m_cardParking));
    cards->addWidget(makeCard("Today's Revenue", "#EF6C00", m_cardRevenue));

    // ---------- Recent activity table ----------
    auto *actBox = new QGroupBox("Recent Hospital Activity", this);
    m_activity = new QTableWidget(actBox);
    OpsUi::setupTable(m_activity, {"Time", "Section", "Description", "Status"});
    {   // Description gets the leftover width; the other columns stay narrow
        auto *h = m_activity->horizontalHeader();
        h->setSectionResizeMode(0, QHeaderView::Fixed);   m_activity->setColumnWidth(0, 110);
        h->setSectionResizeMode(1, QHeaderView::Fixed);   m_activity->setColumnWidth(1, 140);
        h->setSectionResizeMode(2, QHeaderView::Stretch);
        h->setSectionResizeMode(3, QHeaderView::Fixed);   m_activity->setColumnWidth(3, 120);
    }
    auto *actLay = new QVBoxLayout(actBox);
    actLay->addWidget(m_activity);

    // ---------- Quick actions ----------
    auto *qaBox = new QGroupBox("Quick Actions", this);
    m_actionsLayout = new QGridLayout(qaBox);
    m_actionsLayout->setSpacing(10);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(22, 18, 22, 18);
    root->setSpacing(14);
    root->addLayout(header);
    root->addLayout(cards);
    root->addWidget(actBox, 1);
    root->addWidget(qaBox);

    connect(refresh, &QPushButton::clicked, this, &DashboardScreen::refreshData);

    setUser(m_userName, m_role);
    refreshData();
}

QFrame *DashboardScreen::makeCard(const QString &title, const QString &color, QLabel *&valueLabel)
{
    auto *card = new QFrame(this);
    card->setObjectName("card");
    card->setStyleSheet(QString("#card{background:white;border:1px solid #CFD8DC;"
                                "border-left:6px solid %1;border-radius:6px;}").arg(color));
    card->setMinimumHeight(95);

    auto *t = new QLabel(title, card);
    t->setStyleSheet("color:#546E7A;font-size:13px;");
    valueLabel = new QLabel("0", card);
    valueLabel->setStyleSheet(QString("color:%1;font-size:30px;font-weight:bold;").arg(color));

    auto *l = new QVBoxLayout(card);
    l->setContentsMargins(16, 10, 10, 10);
    l->addWidget(t);
    l->addWidget(valueLabel);
    return card;
}

void DashboardScreen::setUser(const QString &name, const QString &role)
{
    m_userName = name;
    m_role = role;
    m_welcome->setText(QString("Welcome, %1  (%2)").arg(name, role));
    m_date->setText(QDate::currentDate().toString("dddd, dd MMMM yyyy"));
    rebuildQuickActions();
}

void DashboardScreen::setCardValues(int emergencyCases, int appointmentsToday,
                                    int freeParkingSlots, double revenueToday)
{
    m_cardEmergency->setText(QString::number(emergencyCases));
    m_cardAppointments->setText(QString::number(appointmentsToday));
    m_cardParking->setText(QString::number(freeParkingSlots));
    m_cardRevenue->setText(OpsUi::money(revenueToday));
}

void DashboardScreen::refreshData()
{
    // PLACEHOLDER: dummy numbers. TODO (backend phase): load real counts from the database.
    m_date->setText(QDate::currentDate().toString("dddd, dd MMMM yyyy"));
    setCardValues(7, 42, 28, 185500);
    loadDummyActivity();
}

void DashboardScreen::loadDummyActivity()
{
    m_activity->setRowCount(0);
    const QList<QStringList> rows = {
        {"09:15 AM", "Emergency",    "Emergency case registered - Priority: Critical", "Pending"},
        {"09:40 AM", "Appointments", "Appointment booked - Dr. Ahmed (Cardiology)",    "Done"},
        {"10:05 AM", "Billing",      "Voucher V-1004 created for Rs 4,500",            "Unpaid"},
        {"10:30 AM", "Parking",      "Vehicle LEA-1234 checked in (Slot V-03)",        "Done"},
        {"11:10 AM", "Laboratory",   "Blood test result uploaded",                      "Completed"},
        {"11:45 AM", "Billing",      "Payment of Rs 2,000 received - Receipt R-5003",  "Paid"},
    };
    for (const auto &r : rows) {
        const int row = OpsUi::addRow(m_activity, r);
        OpsUi::colorStatus(m_activity->item(row, 3));
    }
}

QList<QPair<QString, QString>> DashboardScreen::actionsForRole(const QString &role) const
{
    const QPair<QString, QString> emergency{"Register Emergency", "Emergency"};
    const QPair<QString, QString> patient{"Add Patient", "Patients"};
    const QPair<QString, QString> appointment{"Book Appointment", "Appointments"};
    const QPair<QString, QString> voucher{"Create Voucher", "Billing"};
    const QPair<QString, QString> parking{"Vehicle Check-In", "Parking"};
    const QPair<QString, QString> reports{"Open Reports", "Reports"};

    if (role == "Admin")             return {emergency, patient, appointment, voucher, parking, reports};
    if (role == "Doctor")            return {patient, appointment, reports};
    if (role == "Receptionist")      return {patient, appointment, voucher};
    if (role == "Triage Officer")    return {emergency, patient, reports};
    if (role == "Lab Tech")          return {reports};
    if (role == "Cashier")           return {voucher, reports};
    if (role == "Parking Attendant") return {parking, reports};
    return {reports};
}

void DashboardScreen::rebuildQuickActions()
{
    // remove old buttons
    while (QLayoutItem *item = m_actionsLayout->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    const auto actions = actionsForRole(m_role);
    int col = 0, row = 0;
    for (const auto &a : actions) {
        auto *b = new QPushButton(a.first);
        OpsUi::styleSecondary(b);
        b->setMinimumHeight(40);
        const QString page = a.second;
        connect(b, &QPushButton::clicked, this, [this, page]() { emit navigateRequested(page); });
        m_actionsLayout->addWidget(b, row, col);
        if (++col == 3) { col = 0; ++row; }
    }
}
