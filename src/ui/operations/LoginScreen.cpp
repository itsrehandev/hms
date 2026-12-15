#include "LoginScreen.h"
#include "OpsCommon.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

LoginScreen::LoginScreen(QWidget *parent) : QWidget(parent)
{
    setObjectName("loginRoot");
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("#loginRoot{background:#E3F2FD;}");

    // ---- the white login box ----
    auto *box = new QFrame(this);
    box->setObjectName("loginBox");
    box->setFixedWidth(430);
    box->setStyleSheet("#loginBox{background:white;border:1px solid #BBDEFB;border-radius:10px;}"
                       "QLabel{color:#263238;}"
                       "QLineEdit,QComboBox{padding:7px;border:1px solid #90A4AE;border-radius:4px;"
                       "background:white;color:#263238;}"
                       "QLineEdit:focus,QComboBox:focus{border:1px solid #1565C0;}");

    auto *title = new QLabel("Hospital Management System", box);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size:22px;font-weight:bold;color:#0D47A1;");
    auto *subtitle = new QLabel("Please sign in to continue", box);
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setStyleSheet("color:#607D8B;");

    m_username = new QLineEdit(box);
    m_username->setPlaceholderText("Enter username");

    m_password = new QLineEdit(box);
    m_password->setPlaceholderText("Enter password");
    m_password->setEchoMode(QLineEdit::Password);

    m_showPass = new QCheckBox("Show password", box);

    m_role = new QComboBox(box);
    m_role->addItems({"Admin", "Doctor", "Receptionist", "Triage Officer", "Lab Tech", "Cashier",
                      "Parking Attendant"});

    m_error = new QLabel(box);
    m_error->setWordWrap(true);
    m_error->setAlignment(Qt::AlignCenter);
    m_error->setStyleSheet("color:#C62828;background:#FFEBEE;border:1px solid #EF9A9A;"
                           "border-radius:4px;padding:6px;");
    m_error->hide(); // hidden by default

    m_loginBtn = new QPushButton("Login", box);
    OpsUi::stylePrimary(m_loginBtn);
    m_loginBtn->setMinimumHeight(38);
    m_loginBtn->setDefault(true);

    m_demoBtn = new QPushButton("Quick Demo Login", box);
    OpsUi::styleSecondary(m_demoBtn);
    m_demoBtn->setMinimumHeight(34);

    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignLeft);
    form->setVerticalSpacing(12);
    form->addRow("Username", m_username);
    form->addRow("Password", m_password);
    form->addRow("", m_showPass);
    form->addRow("Role", m_role);

    auto *boxLayout = new QVBoxLayout(box);
    boxLayout->setContentsMargins(32, 28, 32, 28);
    boxLayout->setSpacing(12);
    boxLayout->addWidget(title);
    boxLayout->addWidget(subtitle);
    boxLayout->addSpacing(8);
    boxLayout->addLayout(form);
    boxLayout->addWidget(m_error);
    boxLayout->addWidget(m_loginBtn);
    boxLayout->addWidget(m_demoBtn);

    // ---- center the box in the window ----
    auto *hRow = new QHBoxLayout;
    hRow->addStretch();
    hRow->addWidget(box);
    hRow->addStretch();

    auto *root = new QVBoxLayout(this);
    root->addStretch();
    root->addLayout(hRow);
    root->addStretch();

    // ---- connections ----
    connect(m_loginBtn, &QPushButton::clicked, this, &LoginScreen::onLoginClicked);
    connect(m_demoBtn, &QPushButton::clicked, this, &LoginScreen::onDemoLoginClicked);
    connect(m_showPass, &QCheckBox::toggled, this, &LoginScreen::onShowPasswordToggled);
    connect(m_username, &QLineEdit::returnPressed, this, &LoginScreen::onLoginClicked);
    connect(m_password, &QLineEdit::returnPressed, this, &LoginScreen::onLoginClicked);
}

void LoginScreen::clearForm()
{
    m_username->clear();
    m_password->clear();
    m_showPass->setChecked(false);
    m_role->setCurrentIndex(0);
    m_error->hide();
    m_username->setFocus();
}

void LoginScreen::onShowPasswordToggled(bool show)
{
    m_password->setEchoMode(show ? QLineEdit::Normal : QLineEdit::Password);
}

void LoginScreen::onLoginClicked()
{
    const QString user = m_username->text().trimmed();
    const QString pass = m_password->text();
    const QString role = m_role->currentText();

    if (user.isEmpty() || pass.isEmpty()) {
        showError("Please enter both username and password.");
        return;
    }
    if (!checkCredentials(user, pass, role)) {
        showError("Invalid username, password or role. Please try again.");
        return;
    }
    m_error->hide();
    emit loginSuccessful(user, role);
}

void LoginScreen::onDemoLoginClicked()
{
    // For testing & the final presentation: fill the form and sign in as Admin.
    m_username->setText("admin");
    m_password->setText("demo1234");
    m_role->setCurrentText("Admin");
    m_error->hide();
    emit loginSuccessful("admin", "Admin");
}

bool LoginScreen::checkCredentials(const QString &username, const QString &password,
                                   const QString &role) const
{
    Q_UNUSED(username);
    Q_UNUSED(role);
    // PLACEHOLDER (dummy rule): any password with 4+ characters is accepted.
    // TODO (backend phase): verify against the Users table in Oracle.
    return password.length() >= 4;
}

void LoginScreen::showError(const QString &message)
{
    m_error->setText(message);
    m_error->show();
}
