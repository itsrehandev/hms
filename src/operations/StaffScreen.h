// StaffScreen.h  -  Task 3: Staff Management Screen (UI only)
// Contains BOTH the screen and its Add/Edit popup (StaffDialog).
#pragma once

#include <QDate>
#include <QDialog>
#include <QWidget>

class QComboBox;
class QDateEdit;
class QLineEdit;
class QSpinBox;
class QTableWidget;
class QPushButton;

// ------------------------------------------------------------------
// Popup: Add / Edit Staff form
// ------------------------------------------------------------------
class StaffDialog : public QDialog
{
    Q_OBJECT
public:
    struct Data {
        QString name, cnic, designation, department, shift, phone;
        int salary = 0;
        QDate hireDate = QDate::currentDate();
    };

    explicit StaffDialog(QWidget *parent = nullptr, bool editMode = false);
    void setData(const Data &d);
    Data data() const;
    void accept() override;   // validates before closing

private:
    QLineEdit *m_name, *m_cnic, *m_phone;
    QComboBox *m_designation, *m_department, *m_shift;
    QSpinBox  *m_salary;
    QDateEdit *m_hireDate;
};

// ------------------------------------------------------------------
// Screen
// ------------------------------------------------------------------
class StaffScreen : public QWidget
{
    Q_OBJECT
public:
    explicit StaffScreen(QWidget *parent = nullptr);

private slots:
    void applyFilters();
    void onAdd();
    void onEdit();
    void onDelete();
    void onChangeShift();
    void onToggleStatus();
    void updateButtons();

private:
    // table column numbers
    enum Col { Id, Name, Role, Department, Shift, Phone, Salary, Status, Cnic, HireDate, ColCount };

    int  currentRow() const;
    void fillRow(int row, const QString &id, const StaffDialog::Data &d, const QString &status);
    void loadDummyData();   // PLACEHOLDER data
    QString nextId();

    QLineEdit *m_search = nullptr;
    QComboBox *m_roleFilter = nullptr;
    QComboBox *m_shiftFilter = nullptr;
    QTableWidget *m_table = nullptr;
    QPushButton *m_editBtn = nullptr;
    QPushButton *m_deleteBtn = nullptr;
    QPushButton *m_shiftBtn = nullptr;
    QPushButton *m_statusBtn = nullptr;
    int m_idCounter = 1000;
};
