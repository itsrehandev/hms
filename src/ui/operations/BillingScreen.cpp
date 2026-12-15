#include "BillingScreen.h"
#include "OpsCommon.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>

static const QStringList kSources = {"Emergency", "OPD", "Lab", "Parking"};
static const QStringList kMethods = {"Cash", "Card", "Bank Transfer"};
static const int kItemsRole = Qt::UserRole + 1;   // voucher service lines stored on column 0

// =====================================================================
//  CreateVoucherDialog
// =====================================================================
CreateVoucherDialog::CreateVoucherDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle("Create Fee Voucher");
    setModal(true);
    setMinimumWidth(520);

    m_patient = new QLineEdit(this);
    m_patient->setPlaceholderText("Patient name");
    m_source = new QComboBox(this);
    m_source->addItems(kSources);

    auto *form = new QFormLayout;
    form->addRow("Patient Name *", m_patient);
    form->addRow("Source", m_source);

    // service line entry
    m_service = new QLineEdit(this);
    m_service->setPlaceholderText("Service (e.g. Consultation, Blood Test)");
    m_amount = new QDoubleSpinBox(this);
    m_amount->setRange(0, 10000000);
    m_amount->setDecimals(0);
    m_amount->setPrefix("Rs ");
    m_amount->setGroupSeparatorShown(true);
    auto *addBtn = new QPushButton("Add Service", this);
    OpsUi::stylePrimary(addBtn);
    auto *removeBtn = new QPushButton("Remove Selected", this);
    OpsUi::styleSecondary(removeBtn);

    auto *entry = new QHBoxLayout;
    entry->addWidget(m_service, 1);
    entry->addWidget(m_amount);
    entry->addWidget(addBtn);

    m_items = new QTableWidget(this);
    OpsUi::setupTable(m_items, {"Service", "Amount"});
    m_items->setMinimumHeight(150);

    m_total = new QLabel("Total: Rs 0", this);
    m_total->setStyleSheet("font-size:16px;font-weight:bold;color:#0D47A1;");

    auto *bottom = new QHBoxLayout;
    bottom->addWidget(removeBtn);
    bottom->addStretch();
    bottom->addWidget(m_total);

    auto *buttons = new QDialogButtonBox(this);
    auto *create = buttons->addButton("Create Voucher", QDialogButtonBox::AcceptRole);
    buttons->addButton(QDialogButtonBox::Cancel);
    OpsUi::styleSuccess(create);
    connect(buttons, &QDialogButtonBox::accepted, this, &CreateVoucherDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *lay = new QVBoxLayout(this);
    lay->addLayout(form);
    lay->addSpacing(6);
    lay->addLayout(entry);
    lay->addWidget(m_items);
    lay->addLayout(bottom);
    lay->addWidget(buttons);

    connect(addBtn, &QPushButton::clicked, this, &CreateVoucherDialog::onAddService);
    connect(m_service, &QLineEdit::returnPressed, this, &CreateVoucherDialog::onAddService);
    connect(removeBtn, &QPushButton::clicked, this, &CreateVoucherDialog::onRemoveService);
}

void CreateVoucherDialog::setPatient(const QString &name, const QString &source)
{
    if (!name.isEmpty()) m_patient->setText(name);
    if (!source.isEmpty()) m_source->setCurrentText(source);
}

QString CreateVoucherDialog::patientName() const { return m_patient->text().trimmed(); }
QString CreateVoucherDialog::source() const { return m_source->currentText(); }

QList<QPair<QString, double>> CreateVoucherDialog::items() const
{
    QList<QPair<QString, double>> list;
    for (int r = 0; r < m_items->rowCount(); ++r)
        list.append({m_items->item(r, 0)->text(), OpsUi::toNumber(m_items->item(r, 1)->text())});
    return list;
}

double CreateVoucherDialog::total() const
{
    double t = 0;
    for (const auto &p : items()) t += p.second;
    return t;
}

void CreateVoucherDialog::onAddService()
{
    const QString service = m_service->text().trimmed();
    if (service.isEmpty() || m_amount->value() <= 0) {
        QMessageBox::warning(this, "Service charge", "Enter a service name and an amount above 0.");
        return;
    }
    OpsUi::addRow(m_items, {service, OpsUi::money(m_amount->value())});
    m_service->clear();
    m_amount->setValue(0);
    m_service->setFocus();
    updateTotal();
}

void CreateVoucherDialog::onRemoveService()
{
    const int r = m_items->currentRow();
    if (r >= 0) { m_items->removeRow(r); updateTotal(); }
}

void CreateVoucherDialog::updateTotal()
{
    m_total->setText("Total: " + OpsUi::money(total()));   // auto-calculated
}

void CreateVoucherDialog::accept()
{
    if (patientName().isEmpty()) {
        QMessageBox::warning(this, "Missing information", "Please enter the patient name.");
        return;
    }
    if (m_items->rowCount() == 0) {
        QMessageBox::warning(this, "Missing information", "Add at least one service charge.");
        return;
    }
    QDialog::accept();
}

// =====================================================================
//  RecordPaymentDialog
// =====================================================================
RecordPaymentDialog::RecordPaymentDialog(const QString &voucherId, const QString &patient,
                                         double balance, QWidget *parent) : QDialog(parent)
{
    setWindowTitle("Record Payment");
    setModal(true);
    setMinimumWidth(360);

    m_amount = new QDoubleSpinBox(this);
    m_amount->setRange(1, balance);
    m_amount->setDecimals(0);
    m_amount->setPrefix("Rs ");
    m_amount->setGroupSeparatorShown(true);
    m_amount->setValue(balance);   // default = pay full balance

    m_method = new QComboBox(this);
    m_method->addItems(kMethods);

    auto *form = new QFormLayout;
    form->addRow("Voucher", new QLabel(voucherId, this));
    form->addRow("Patient", new QLabel(patient, this));
    form->addRow("Balance Due", new QLabel(OpsUi::money(balance), this));
    form->addRow("Amount Paying", m_amount);
    form->addRow("Payment Method", m_method);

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

double RecordPaymentDialog::amount() const { return m_amount->value(); }
QString RecordPaymentDialog::method() const { return m_method->currentText(); }

// =====================================================================
//  BillingScreen
// =====================================================================
BillingScreen::BillingScreen(QWidget *parent) : QWidget(parent)
{
    setObjectName("billRoot");
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("#billRoot{background:#F4F8FC;}"
                  "QLineEdit,QComboBox,QDateEdit{padding:6px;border:1px solid #90A4AE;"
                  "border-radius:4px;background:white;color:#263238;}"
                  "QTabWidget::pane{border:1px solid #CFD8DC;background:white;}"
                  "QTabBar::tab{padding:9px 22px;background:#E3F2FD;color:#0D47A1;"
                  "border:1px solid #CFD8DC;font-weight:bold;}"
                  "QTabBar::tab:selected{background:#1565C0;color:white;}");

    m_tabs = new QTabWidget(this);
    m_tabs->addTab(buildVoucherTab(), "Fee Vouchers");
    m_tabs->addTab(buildReceiptTab(), "Payment Receipts");

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(22, 18, 22, 18);
    root->setSpacing(12);
    root->addWidget(OpsUi::makeTitle("Billing - Vouchers & Receipts", this));
    root->addWidget(m_tabs, 1);

    loadDummyData();
    applyVoucherFilters();
    applyReceiptFilters();
    updateButtons();
}

// ---------------------------------------------------------------- tab 1
QWidget *BillingScreen::buildVoucherTab()
{
    auto *page = new QWidget;

    m_vSearch = new QLineEdit(page);
    m_vSearch->setPlaceholderText("Search by Voucher ID or Patient Name...");
    m_vSearch->setClearButtonEnabled(true);
    m_vStatus = new QComboBox(page);
    m_vStatus->addItems({"All Statuses", "Unpaid", "Partially Paid", "Paid", "Cancelled"});
    m_vSource = new QComboBox(page);
    m_vSource->addItem("All Sources");
    m_vSource->addItems(kSources);

    auto *filters = new QHBoxLayout;
    filters->addWidget(m_vSearch, 1);
    filters->addWidget(new QLabel("Status:", page));
    filters->addWidget(m_vStatus);
    filters->addWidget(new QLabel("Source:", page));
    filters->addWidget(m_vSource);

    m_vTable = new QTableWidget(page);
    OpsUi::setupTable(m_vTable, {"Voucher ID", "Patient", "Source", "Date", "Total", "Paid",
                                 "Balance", "Status"});

    auto *createBtn = new QPushButton("＋ Create Voucher", page);
    OpsUi::styleSuccess(createBtn);
    m_viewBtn = new QPushButton("View Breakdown", page);
    OpsUi::stylePrimary(m_viewBtn);
    m_payBtn = new QPushButton("Record Payment", page);
    OpsUi::stylePrimary(m_payBtn);
    m_cancelBtn = new QPushButton("Cancel / Void Voucher", page);
    OpsUi::styleDanger(m_cancelBtn);

    auto *btns = new QHBoxLayout;
    btns->addWidget(createBtn);
    btns->addStretch();
    btns->addWidget(m_viewBtn);
    btns->addWidget(m_payBtn);
    btns->addWidget(m_cancelBtn);

    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(12, 12, 12, 12);
    lay->addLayout(filters);
    lay->addWidget(m_vTable, 1);
    lay->addLayout(btns);

    connect(m_vSearch, &QLineEdit::textChanged, this, &BillingScreen::applyVoucherFilters);
    connect(m_vStatus, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &BillingScreen::applyVoucherFilters);
    connect(m_vSource, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &BillingScreen::applyVoucherFilters);
    connect(createBtn, &QPushButton::clicked, this, [this]() { openCreateVoucher(); });
    connect(m_viewBtn, &QPushButton::clicked, this, &BillingScreen::onViewBreakdown);
    connect(m_payBtn, &QPushButton::clicked, this, &BillingScreen::onRecordPayment);
    connect(m_cancelBtn, &QPushButton::clicked, this, &BillingScreen::onCancelVoucher);
    connect(m_vTable, &QTableWidget::itemSelectionChanged, this, &BillingScreen::updateButtons);
    return page;
}

// ---------------------------------------------------------------- tab 2
QWidget *BillingScreen::buildReceiptTab()
{
    auto *page = new QWidget;

    m_rSearch = new QLineEdit(page);
    m_rSearch->setPlaceholderText("Search by Receipt ID, Voucher ID or Patient Name...");
    m_rSearch->setClearButtonEnabled(true);
    m_rMethod = new QComboBox(page);
    m_rMethod->addItem("All Methods");
    m_rMethod->addItems(kMethods);
    m_rUseDate = new QCheckBox("Date:", page);
    m_rDate = new QDateEdit(QDate::currentDate(), page);
    m_rDate->setCalendarPopup(true);
    m_rDate->setDisplayFormat("dd MMM yyyy");
    m_rDate->setEnabled(false);

    auto *filters = new QHBoxLayout;
    filters->addWidget(m_rSearch, 1);
    filters->addWidget(new QLabel("Method:", page));
    filters->addWidget(m_rMethod);
    filters->addWidget(m_rUseDate);
    filters->addWidget(m_rDate);

    m_rTable = new QTableWidget(page);
    OpsUi::setupTable(m_rTable, {"Receipt ID", "Voucher ID", "Patient", "Date", "Amount Paid",
                                 "Method"});

    m_previewBtn = new QPushButton("Preview / Print Receipt", page);
    OpsUi::stylePrimary(m_previewBtn);
    auto *btns = new QHBoxLayout;
    btns->addStretch();
    btns->addWidget(m_previewBtn);

    auto *lay = new QVBoxLayout(page);
    lay->setContentsMargins(12, 12, 12, 12);
    lay->addLayout(filters);
    lay->addWidget(m_rTable, 1);
    lay->addLayout(btns);

    connect(m_rSearch, &QLineEdit::textChanged, this, &BillingScreen::applyReceiptFilters);
    connect(m_rMethod, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &BillingScreen::applyReceiptFilters);
    connect(m_rUseDate, &QCheckBox::toggled, this, [this](bool on) {
        m_rDate->setEnabled(on);
        applyReceiptFilters();
    });
    connect(m_rDate, &QDateEdit::dateChanged, this, &BillingScreen::applyReceiptFilters);
    connect(m_previewBtn, &QPushButton::clicked, this, &BillingScreen::onPreviewReceipt);
    connect(m_rTable, &QTableWidget::itemSelectionChanged, this, &BillingScreen::updateButtons);
    connect(m_rTable, &QTableWidget::cellDoubleClicked, this, [this]() { onPreviewReceipt(); });
    return page;
}

// ---------------------------------------------------------------- helpers
void BillingScreen::updateButtons()
{
    const int r = m_vTable->currentRow();
    const bool has = r >= 0 && !m_vTable->selectedItems().isEmpty();
    const QString status = has ? m_vTable->item(r, VStatus)->text() : QString();
    m_viewBtn->setEnabled(has);
    m_payBtn->setEnabled(has && (status == "Unpaid" || status == "Partially Paid"));
    m_cancelBtn->setEnabled(has && (status == "Unpaid" || status == "Partially Paid"));
    m_previewBtn->setEnabled(m_rTable->currentRow() >= 0 && !m_rTable->selectedItems().isEmpty());
}

int BillingScreen::addVoucherRow(const QString &id, const QString &patient, const QString &source,
                                 const QDate &date, const QList<QPair<QString, double>> &items,
                                 double paid, const QString &status)
{
    double total = 0;
    QStringList lines;
    for (const auto &p : items) {
        total += p.second;
        lines << p.first + "|" + QString::number(p.second);
    }
    const int row = m_vTable->rowCount();
    m_vTable->insertRow(row);
    const QStringList cells = {id, patient, source, date.toString("dd MMM yyyy"), OpsUi::money(total),
                               OpsUi::money(paid), OpsUi::money(total - paid), status};
    for (int c = 0; c < cells.size(); ++c)
        m_vTable->setItem(row, c, new QTableWidgetItem(cells[c]));
    m_vTable->item(row, VId)->setData(kItemsRole, lines);
    m_vTable->item(row, VTotal)->setData(Qt::UserRole, total);
    m_vTable->item(row, VPaid)->setData(Qt::UserRole, paid);
    OpsUi::colorStatus(m_vTable->item(row, VStatus));
    return row;
}

void BillingScreen::refreshVoucherRow(int row, double paid, const QString &status)
{
    const double total = m_vTable->item(row, VTotal)->data(Qt::UserRole).toDouble();
    m_vTable->item(row, VPaid)->setText(OpsUi::money(paid));
    m_vTable->item(row, VPaid)->setData(Qt::UserRole, paid);
    m_vTable->item(row, VBalance)->setText(OpsUi::money(total - paid));
    m_vTable->item(row, VStatus)->setText(status);
    OpsUi::colorStatus(m_vTable->item(row, VStatus));
}

int BillingScreen::addReceiptRow(const QString &id, const QString &voucher, const QString &patient,
                                 const QDate &date, double amount, const QString &method)
{
    const int row = OpsUi::addRow(m_rTable, {id, voucher, patient, date.toString("dd MMM yyyy"),
                                             OpsUi::money(amount), method});
    m_rTable->item(row, RDate)->setData(Qt::UserRole, date);
    return row;
}

// ---------------------------------------------------------------- filters
void BillingScreen::applyVoucherFilters()
{
    const QString text = m_vSearch->text().trimmed();
    const QString status = m_vStatus->currentIndex() == 0 ? QString() : m_vStatus->currentText();
    const QString source = m_vSource->currentIndex() == 0 ? QString() : m_vSource->currentText();
    for (int r = 0; r < m_vTable->rowCount(); ++r) {
        bool show = text.isEmpty()
            || m_vTable->item(r, VId)->text().contains(text, Qt::CaseInsensitive)
            || m_vTable->item(r, VPatient)->text().contains(text, Qt::CaseInsensitive);
        if (show && !status.isEmpty()) show = m_vTable->item(r, VStatus)->text() == status;
        if (show && !source.isEmpty()) show = m_vTable->item(r, VSource)->text() == source;
        m_vTable->setRowHidden(r, !show);
    }
}

void BillingScreen::applyReceiptFilters()
{
    const QString text = m_rSearch->text().trimmed();
    const QString method = m_rMethod->currentIndex() == 0 ? QString() : m_rMethod->currentText();
    for (int r = 0; r < m_rTable->rowCount(); ++r) {
        bool show = text.isEmpty()
            || m_rTable->item(r, RId)->text().contains(text, Qt::CaseInsensitive)
            || m_rTable->item(r, RVoucher)->text().contains(text, Qt::CaseInsensitive)
            || m_rTable->item(r, RPatient)->text().contains(text, Qt::CaseInsensitive);
        if (show && !method.isEmpty()) show = m_rTable->item(r, RMethod)->text() == method;
        if (show && m_rUseDate->isChecked())
            show = m_rTable->item(r, RDate)->data(Qt::UserRole).toDate() == m_rDate->date();
        m_rTable->setRowHidden(r, !show);
    }
}

// ---------------------------------------------------------------- actions
void BillingScreen::openCreateVoucher(const QString &patientName, const QString &source)
{
    m_tabs->setCurrentIndex(0);
    CreateVoucherDialog dlg(this);
    dlg.setPatient(patientName, source);
    if (dlg.exec() != QDialog::Accepted) return;

    // PLACEHOLDER: only adds to the table. TODO (backend phase): INSERT voucher + items.
    const QString id = QString("V-%1").arg(++m_voucherCounter);
    addVoucherRow(id, dlg.patientName(), dlg.source(), QDate::currentDate(), dlg.items(), 0, "Unpaid");
    applyVoucherFilters();
}

void BillingScreen::onViewBreakdown()
{
    const int r = m_vTable->currentRow();
    if (r < 0) return;

    QDialog dlg(this);
    dlg.setWindowTitle("Voucher Breakdown - " + m_vTable->item(r, VId)->text());
    dlg.setMinimumWidth(420);

    auto *info = new QLabel(QString("<b>Patient:</b> %1 &nbsp;&nbsp; <b>Source:</b> %2 &nbsp;&nbsp; "
                                    "<b>Status:</b> %3")
                                .arg(m_vTable->item(r, VPatient)->text(),
                                     m_vTable->item(r, VSource)->text(),
                                     m_vTable->item(r, VStatus)->text()), &dlg);
    auto *table = new QTableWidget(&dlg);
    OpsUi::setupTable(table, {"Service", "Amount"});
    const QStringList lines = m_vTable->item(r, VId)->data(kItemsRole).toStringList();
    for (const QString &l : lines) {
        const QStringList parts = l.split('|');
        OpsUi::addRow(table, {parts.value(0), OpsUi::money(parts.value(1).toDouble())});
    }
    auto *summary = new QLabel(QString("<b>Total:</b> %1 &nbsp;&nbsp; <b>Paid:</b> %2 &nbsp;&nbsp; "
                                       "<b>Balance:</b> %3")
                                   .arg(m_vTable->item(r, VTotal)->text(),
                                        m_vTable->item(r, VPaid)->text(),
                                        m_vTable->item(r, VBalance)->text()), &dlg);
    auto *close = new QPushButton("Close", &dlg);
    OpsUi::styleSecondary(close);
    connect(close, &QPushButton::clicked, &dlg, &QDialog::accept);

    auto *lay = new QVBoxLayout(&dlg);
    lay->addWidget(info);
    lay->addWidget(table);
    lay->addWidget(summary);
    lay->addWidget(close, 0, Qt::AlignRight);
    dlg.exec();
}

void BillingScreen::onRecordPayment()
{
    const int r = m_vTable->currentRow();
    if (r < 0) return;
    const QString status = m_vTable->item(r, VStatus)->text();
    if (status != "Unpaid" && status != "Partially Paid") {
        QMessageBox::information(this, "Record Payment",
                                 "Payments can only be recorded on Unpaid or Partially Paid vouchers.");
        return;
    }
    const double total = m_vTable->item(r, VTotal)->data(Qt::UserRole).toDouble();
    const double paid = m_vTable->item(r, VPaid)->data(Qt::UserRole).toDouble();
    const QString voucher = m_vTable->item(r, VId)->text();
    const QString patient = m_vTable->item(r, VPatient)->text();

    RecordPaymentDialog dlg(voucher, patient, total - paid, this);
    if (dlg.exec() != QDialog::Accepted) return;

    // PLACEHOLDER: updates the table only. TODO (backend phase): INSERT payment, UPDATE voucher.
    const double newPaid = paid + dlg.amount();
    refreshVoucherRow(r, newPaid, newPaid >= total ? "Paid" : "Partially Paid");

    const QString receiptId = QString("R-%1").arg(++m_receiptCounter);
    const int rr = addReceiptRow(receiptId, voucher, patient, QDate::currentDate(), dlg.amount(),
                                 dlg.method());
    applyVoucherFilters();
    applyReceiptFilters();
    updateButtons();

    if (QMessageBox::question(this, "Payment recorded",
            QString("Receipt %1 created. Preview it now?").arg(receiptId)) == QMessageBox::Yes) {
        OpsUi::showHtmlPreview(this, "Receipt " + receiptId, receiptHtml(rr), receiptId + ".pdf");
    }
}

void BillingScreen::onCancelVoucher()
{
    const int r = m_vTable->currentRow();
    if (r < 0) return;
    const QString id = m_vTable->item(r, VId)->text();
    if (QMessageBox::question(this, "Cancel voucher",
            QString("Cancel / void voucher %1?").arg(id)) != QMessageBox::Yes)
        return;
    // PLACEHOLDER: TODO (backend phase): UPDATE voucher status = 'Cancelled'.
    refreshVoucherRow(r, m_vTable->item(r, VPaid)->data(Qt::UserRole).toDouble(), "Cancelled");
    applyVoucherFilters();
    updateButtons();
}

void BillingScreen::onPreviewReceipt()
{
    const int r = m_rTable->currentRow();
    if (r < 0) return;
    const QString id = m_rTable->item(r, RId)->text();
    OpsUi::showHtmlPreview(this, "Receipt " + id, receiptHtml(r), id + ".pdf");
}

QString BillingScreen::receiptHtml(int r) const
{
    auto t = [this, r](int c) { return m_rTable->item(r, c)->text(); };
    return QString(
        "<div style='font-family:sans-serif;'>"
        "<h2 style='text-align:center;color:#0D47A1;'>Hospital Management System</h2>"
        "<h3 style='text-align:center;'>PAYMENT RECEIPT</h3><hr>"
        "<table width='100%' cellpadding='5'>"
        "<tr><td><b>Receipt No:</b></td><td>%1</td></tr>"
        "<tr><td><b>Voucher No:</b></td><td>%2</td></tr>"
        "<tr><td><b>Patient:</b></td><td>%3</td></tr>"
        "<tr><td><b>Date:</b></td><td>%4</td></tr>"
        "<tr><td><b>Payment Method:</b></td><td>%5</td></tr>"
        "<tr><td><b>Amount Paid:</b></td><td><b>%6</b></td></tr></table><hr>"
        "<p style='text-align:center;color:gray;'>Thank you. This is a computer generated receipt.</p>"
        "</div>")
        .arg(t(RId), t(RVoucher), t(RPatient), t(RDate), t(RMethod), t(RAmount));
}

void BillingScreen::loadDummyData()
{
    // PLACEHOLDER sample data for the demo.
    const QDate today = QDate::currentDate();
    addVoucherRow("V-1001", "Ali Raza", "OPD", today.addDays(-2),
                  {{"Consultation", 1500}, {"ECG", 1000}}, 2500, "Paid");
    addVoucherRow("V-1002", "Fatima Noor", "Emergency", today.addDays(-1),
                  {{"Emergency Fee", 3000}, {"X-Ray", 2000}, {"Medicines", 1500}}, 3000, "Partially Paid");
    addVoucherRow("V-1003", "Hassan Javed", "Lab", today.addDays(-1),
                  {{"Blood CP", 800}, {"Liver Function Test", 1700}}, 0, "Unpaid");
    addVoucherRow("V-1004", "Zainab Tariq", "OPD", today,
                  {{"Consultation", 2500}, {"Ultrasound", 2000}}, 0, "Unpaid");
    addVoucherRow("V-1005", "Omar Sheikh", "Parking", today,
                  {{"Parking Fee (5 hrs)", 250}}, 250, "Paid");
    m_voucherCounter = 1005;

    addReceiptRow("R-5001", "V-1001", "Ali Raza", today.addDays(-2), 2500, "Cash");
    addReceiptRow("R-5002", "V-1002", "Fatima Noor", today.addDays(-1), 3000, "Card");
    addReceiptRow("R-5003", "V-1005", "Omar Sheikh", today, 250, "Cash");
    m_receiptCounter = 5003;
}
