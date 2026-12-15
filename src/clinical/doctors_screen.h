
#ifndef DOCTORS_SCREEN_H
#define DOCTORS_SCREEN_H

#include <QWidget>

class QTableWidget;
class QLineEdit;
class QComboBox;

class DoctorsScreen : public QWidget
{
public:
    explicit DoctorsScreen(QWidget *parent = nullptr);

private:
    QTableWidget *doctorTable;
    QTableWidget *departmentTable;
    QLineEdit *searchInput;
    QComboBox *departmentFilter;
    QComboBox *sortFilter;

    void setupUI();
    void addDoctor();
    void editDoctor();
    void deleteDoctor();
    void changeAvailability();
    void manageDepartments();
    void addDepartment();
    void editDepartment();
    void deleteDepartment();
    void refreshDepartmentFilter();
    void applyFilters();
};

#endif
