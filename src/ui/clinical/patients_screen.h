
#ifndef PATIENTS_SCREEN_H
#define PATIENTS_SCREEN_H

#include <QWidget>

class QTableWidget;
class QLineEdit;
class QComboBox;
class QLabel;

class PatientsScreen : public QWidget
{
public:
    explicit PatientsScreen(QWidget *parent = nullptr);

private:
    QTableWidget *patientTable;
    QLineEdit *searchInput;
    QComboBox *genderFilter;
    QComboBox *statusFilter;

    void setupUI();
    void addPatient();
    void editPatient();
    void deletePatient();
};

#endif
