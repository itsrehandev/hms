
#ifndef APPOINTMENTS_SCREEN_H
#define APPOINTMENTS_SCREEN_H

#include <QWidget>

class QTableWidget;
class QLineEdit;
class QComboBox;

class AppointmentsScreen : public QWidget
{
public:
    explicit AppointmentsScreen(QWidget *parent = nullptr);

private:
    QTableWidget *appointmentTable;
    QLineEdit *searchInput;
    QComboBox *statusFilter;

    void setupUI();
    void addAppointment();
    void cancelAppointment();
};

#endif
