
#ifndef EMERGENCY_SCREEN_H
#define EMERGENCY_SCREEN_H

#include <QWidget>

class QTableWidget;
class QLabel;
class QTextEdit;
class QComboBox;

class EmergencyScreen : public QWidget
{
public:
    explicit EmergencyScreen(QWidget *parent = nullptr);

private:
    QTableWidget *patientTable;
    QTextEdit *notes;
    QComboBox *priorityFilter;
    QLabel *criticalCount;
    QLabel *queueCount;
    QLabel *bedCount;

    void setupUI();
    void registerPatient();
    void treatNextPatient();
    void undoAction();
};

#endif
