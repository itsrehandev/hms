
#ifndef SYSTEM_MONITOR_SCREEN_H
#define SYSTEM_MONITOR_SCREEN_H

#include <QWidget>

class QTableWidget;
class QLineEdit;
class QComboBox;
class QLabel;

class SystemMonitorScreen : public QWidget
{
public:
    explicit SystemMonitorScreen(QWidget *parent = nullptr);

private:
    QTableWidget *performanceTable;
    QTableWidget *logsTable;
    QLineEdit *logSearch;
    QComboBox *sectionFilter;

    void setupUI();
    void loadPerformanceData();
    void loadActivityLogs();
    void refreshPerformance();
    void clearPerformance();
    void filterLogs();
    void showLogDetails(int row, int column);
};

#endif
