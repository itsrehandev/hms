#ifndef MAINSCREEN_H
#define MAINSCREEN_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainScreen;
}
QT_END_NAMESPACE

class MainScreen : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainScreen(QWidget *parent = nullptr);
    ~MainScreen() override;

private:
    Ui::MainScreen *ui;
};
#endif // MAINSCREEN_H
