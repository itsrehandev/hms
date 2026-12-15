// LoginScreen.h  -  Task 1: Login Screen (UI only)
#pragma once

#include <QWidget>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;

class LoginScreen : public QWidget
{
    Q_OBJECT
public:
    explicit LoginScreen(QWidget *parent = nullptr);

    // Call this when the user logs out so the form is fresh again.
    void clearForm();

signals:
    // Rehan's MainWindow connects to this: show Dashboard after it fires.
    void loginSuccessful(const QString &username, const QString &role);

private slots:
    void onLoginClicked();
    void onDemoLoginClicked();
    void onShowPasswordToggled(bool show);

private:
    // PLACEHOLDER: real check (Oracle users table) will be added later by the team.
    bool checkCredentials(const QString &username, const QString &password,
                          const QString &role) const;
    void showError(const QString &message);

    QLineEdit   *m_username   = nullptr;
    QLineEdit   *m_password   = nullptr;
    QCheckBox   *m_showPass   = nullptr;
    QComboBox   *m_role       = nullptr;
    QLabel      *m_error      = nullptr;
    QPushButton *m_loginBtn   = nullptr;
    QPushButton *m_demoBtn    = nullptr;
};
