// DashboardScreen.h  -  Task 2: Dashboard Screen (UI only)
#pragma once

#include <QList>
#include <QPair>
#include <QWidget>

class QFrame;
class QGridLayout;
class QLabel;
class QTableWidget;

class DashboardScreen : public QWidget
{
    Q_OBJECT
public:
    explicit DashboardScreen(QWidget *parent = nullptr);

    // MainWindow calls this right after login.
    void setUser(const QString &name, const QString &role);

    // Backend phase: call these to push real numbers into the cards.
    void setCardValues(int emergencyCases, int appointmentsToday, int freeParkingSlots,
                       double revenueToday);

public slots:
    void refreshData();   // Refresh button (currently loads dummy data)

signals:
    // page is one of: "Emergency", "Patients", "Appointments", "Billing", "Parking", "Reports"
    void navigateRequested(const QString &page);

private:
    QFrame *makeCard(const QString &title, const QString &color, QLabel *&valueLabel);
    void rebuildQuickActions();
    QList<QPair<QString, QString>> actionsForRole(const QString &role) const; // {label, page}
    void loadDummyActivity();   // PLACEHOLDER data

    QString m_userName = "User";
    QString m_role = "Admin";

    QLabel *m_welcome = nullptr;
    QLabel *m_date = nullptr;
    QLabel *m_cardEmergency = nullptr;
    QLabel *m_cardAppointments = nullptr;
    QLabel *m_cardParking = nullptr;
    QLabel *m_cardRevenue = nullptr;
    QTableWidget *m_activity = nullptr;
    QGridLayout *m_actionsLayout = nullptr;
};
