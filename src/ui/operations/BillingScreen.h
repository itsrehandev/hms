// BillingScreen.h  -  Task 4: Billing Screen (Vouchers & Receipts) (UI only)
// Contains the screen + its popups: CreateVoucherDialog, RecordPaymentDialog.
// (The "Receipt Preview / Print" popup is OpsUi::showHtmlPreview in OpsCommon.h)
#pragma once

#include <QDialog>
#include <QList>
#include <QPair>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTabWidget;
class QTableWidget;

// ------------------------------------------------------------------
// Popup 1: Create Voucher (one or more service charges, auto total)
// ------------------------------------------------------------------
class CreateVoucherDialog : public QDialog
{
    Q_OBJECT
public:
    explicit CreateVoucherDialog(QWidget *parent = nullptr);
    void setPatient(const QString &name, const QString &source);   // pre-fill (optional)

    QString patientName() const;
    QString source() const;
    QList<QPair<QString, double>> items() const;   // {service, amount}
    double total() const;
    void accept() override;

private slots:
    void onAddService();
    void onRemoveService();

private:
    void updateTotal();
    QLineEdit *m_patient;
    QComboBox *m_source;
    QLineEdit *m_service;
    QDoubleSpinBox *m_amount;
    QTableWidget *m_items;
    QLabel *m_total;
};

// ------------------------------------------------------------------
// Popup 2: Record Payment (amount + method)
// ------------------------------------------------------------------
class RecordPaymentDialog : public QDialog
{
    Q_OBJECT
public:
    RecordPaymentDialog(const QString &voucherId, const QString &patient, double balance,
                        QWidget *parent = nullptr);
    double amount() const;
    QString method() const;

private:
    QDoubleSpinBox *m_amount;
    QComboBox *m_method;
};

// ------------------------------------------------------------------
// Screen
// ------------------------------------------------------------------
class BillingScreen : public QWidget
{
    Q_OBJECT
public:
    explicit BillingScreen(QWidget *parent = nullptr);

public slots:
    // Other screens (Emergency, Patients, Appointments, Lab) can call this to jump
    // straight into "Create Voucher" with the patient already filled in.
    void openCreateVoucher(const QString &patientName = QString(),
                           const QString &source = QString());

private slots:
    void applyVoucherFilters();
    void applyReceiptFilters();
    void onViewBreakdown();
    void onRecordPayment();
    void onCancelVoucher();
    void onPreviewReceipt();
    void updateButtons();

private:
    enum VCol { VId, VPatient, VSource, VDate, VTotal, VPaid, VBalance, VStatus, VColCount };
    enum RCol { RId, RVoucher, RPatient, RDate, RAmount, RMethod, RColCount };

    QWidget *buildVoucherTab();
    QWidget *buildReceiptTab();
    int addVoucherRow(const QString &id, const QString &patient, const QString &source,
                      const QDate &date, const QList<QPair<QString, double>> &items,
                      double paid, const QString &status);
    void refreshVoucherRow(int row, double paid, const QString &status);
    int addReceiptRow(const QString &id, const QString &voucher, const QString &patient,
                      const QDate &date, double amount, const QString &method);
    QString receiptHtml(int receiptRow) const;
    void loadDummyData();   // PLACEHOLDER data

    QTabWidget *m_tabs = nullptr;

    // vouchers tab
    QLineEdit *m_vSearch = nullptr;
    QComboBox *m_vStatus = nullptr;
    QComboBox *m_vSource = nullptr;
    QTableWidget *m_vTable = nullptr;
    QPushButton *m_viewBtn = nullptr;
    QPushButton *m_payBtn = nullptr;
    QPushButton *m_cancelBtn = nullptr;

    // receipts tab
    QLineEdit *m_rSearch = nullptr;
    QComboBox *m_rMethod = nullptr;
    QCheckBox *m_rUseDate = nullptr;
    QDateEdit *m_rDate = nullptr;
    QTableWidget *m_rTable = nullptr;
    QPushButton *m_previewBtn = nullptr;

    int m_voucherCounter = 1000;
    int m_receiptCounter = 5000;
};
