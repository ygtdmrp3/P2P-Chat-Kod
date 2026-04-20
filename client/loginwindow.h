#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>

class SocketClient;

class LoginWindow : public QWidget {
    Q_OBJECT

public:
    explicit LoginWindow(QWidget* parent = nullptr);
    ~LoginWindow() override;

private slots:
    void onRegisterClicked();
    void onLoginClicked();
    void onAuthResult(bool success, QString peerId, QString token, QString errorMsg);
    void onConnectionLost();

private:
    bool tryConnect(bool isRegister);
    void setFormEnabled(bool enabled);
    void setStatus(const QString& msg, bool isError = false);

    QLineEdit*   m_usernameEdit;
    QLineEdit*   m_serverIpEdit;
    QLineEdit*   m_passwordEdit;
    QPushButton* m_registerBtn;
    QPushButton* m_loginBtn;
    QLabel*      m_statusLabel;

    SocketClient* m_client      = nullptr;
    bool          m_isRegister  = false;
};
