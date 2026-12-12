
#ifndef LABORATORY_SCREEN_H
#define LABORATORY_SCREEN_H

#include <QWidget>
#include <QDate>

class QTableWidget;
class QLineEdit;
class QComboBox;
class QTabWidget;

class LaboratoryScreen : public QWidget
{
public:
    explicit LaboratoryScreen(QWidget *parent = nullptr);

private:
    QTableWidget *requestTable;
    QTableWidget *catalogTable;
    QLineEdit *searchInput;
    QComboBox *statusFilter;

    void setupUI();
    void addLabRequest();
    void updateRequestStatus();
    void showResults();
    void addTest();
    void editTest();
    void deleteTest();
};

#endif
