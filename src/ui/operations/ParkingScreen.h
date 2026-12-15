// ParkingScreen.h  -  Task 5: Parking Management Screen (UI only)
// Contains the screen + its popup ParkingCheckoutDialog.
#pragma once

#include <QDateTime>
#include <QDialog>
#include <QList>
#include <QMap>
#include <QWidget>

class QComboBox;
class QLineEdit;
class QPushButton;
class QTableWidget;
class QTimer;
class QGridLayout;

// ------------------------------------------------------------------
// Popup: Parking Check-Out (plate, slot, times, duration, fee, Confirm Payment)
// ------------------------------------------------------------------
class ParkingCheckoutDialog : public QDialog
{
    Q_OBJECT
public:
    ParkingCheckoutDialog(const QString &plate, const QString &slot, const QDateTime &entry,
                          const QDateTime &exit, const QString &duration, const QString &fee,
                          QWidget *parent = nullptr);
};

// ------------------------------------------------------------------
// Screen
// ------------------------------------------------------------------
class ParkingScreen : public QWidget
{
    Q_OBJECT
public:
    explicit ParkingScreen(QWidget *parent = nullptr);

    int freeSlotCount() const;   // handy for the Dashboard card later

private slots:
    void onCheckIn();
    void onQuickCheckOut();
    void onCheckOutSelected();
    void onPrintReceipt();
    void onViewHistory();
    void refreshDurations();
    void updateButtons();

private:
    enum Col { Ticket, Slot, Plate, Type, Entry, Duration, Fee, ColCount };

    QWidget *buildCheckInBox();
    QWidget *buildCheckOutBox();
    QWidget *buildSlotView();
    void addSlots(QGridLayout *grid, const QString &prefix, const QString &zone, int count,
                  int perRow, const QStringList &reserved);
    void setSlotState(const QString &slotId, const QString &state);
    QString findFreeSlot(const QString &zone) const;
    int findRow(const QString &plateOrTicket) const;
    void addVehicleRow(const QString &ticket, const QString &slot, const QString &plate,
                       const QString &type, const QDateTime &entry);
    void openCheckout(int row);

    // PLACEHOLDER fee rule: Rs per hour (rounded up, min 1 hour). Real rule comes later.
    static double hourlyRate(const QString &type);
    static double calcFee(const QString &type, const QDateTime &entry, const QDateTime &exit);
    static QString durationText(const QDateTime &entry, const QDateTime &exit);
    void loadDummyData();

    QLineEdit *m_plateIn = nullptr;
    QComboBox *m_typeIn = nullptr;
    QComboBox *m_zoneIn = nullptr;
    QLineEdit *m_plateOut = nullptr;
    QTableWidget *m_table = nullptr;
    QPushButton *m_outBtn = nullptr;
    QPushButton *m_printBtn = nullptr;
    QTimer *m_timer = nullptr;

    QMap<QString, QPushButton *> m_slotButtons;   // slotId -> button
    QMap<QString, QString> m_slotZone;            // slotId -> zone
    QList<QStringList> m_history;                 // past parking (placeholder list)
    int m_ticketCounter = 100;
};
