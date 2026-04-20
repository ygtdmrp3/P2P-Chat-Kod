#include "loginwindow.h"
#include "socketclient.h"
#include "peerlobbywindow.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QGraphicsDropShadowEffect>

LoginWindow::LoginWindow(QWidget* parent) : QWidget(parent) {
    setWindowTitle("P2P Chat");
    setFixedSize(440, 460);
    setStyleSheet("QWidget { background:#EBEBEB; }");

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(32, 32, 32, 24);
    root->setSpacing(0);

    // ── Logo + title ─────────────────────────────────────────
    auto* header = new QHBoxLayout();
    header->setSpacing(12);

    auto* logo = new QLabel("P2P", this);
    logo->setFixedSize(42, 42);
    logo->setAlignment(Qt::AlignCenter);
    logo->setStyleSheet(
        "background:#43A047; color:white; font-weight:bold;"
        "font-size:13px; border-radius:10px;");
    header->addWidget(logo);

    auto* title = new QLabel("P2P Chat v1.0", this);
    title->setStyleSheet(
        "font-size:22px; font-weight:bold; color:#212121; background:transparent;");
    header->addWidget(title);
    header->addStretch();

    root->addLayout(header);
    root->addSpacing(20);

    // ── White card ───────────────────────────────────────────
    auto* card = new QFrame(this);
    card->setObjectName("loginCard");
    card->setStyleSheet("QFrame#loginCard { background:white; border-radius:12px; border:none; }");
    auto* shadow = new QGraphicsDropShadowEffect(card);
    shadow->setBlurRadius(24);
    shadow->setOffset(0, 3);
    shadow->setColor(QColor(0, 0, 0, 35));
    card->setGraphicsEffect(shadow);

    auto* cardLay = new QVBoxLayout(card);
    cardLay->setContentsMargins(28, 24, 28, 24);
    cardLay->setSpacing(12);

    auto* form = new QFormLayout();
    form->setSpacing(10);
    form->setLabelAlignment(Qt::AlignLeft);

    auto makeLabel = [&](const QString& text) {
        auto* l = new QLabel(text, card);
        l->setStyleSheet("color:#424242; font-size:13px; background:transparent;");
        return l;
    };

    auto makeInput = [&]() {
        auto* e = new QLineEdit(card);
        e->setFixedHeight(40);
        e->setStyleSheet(
            "QLineEdit { background:white; border:1.5px solid #E0E0E0;"
            "border-radius:8px; padding:0 12px; font-size:13px; color:#212121; }"
            "QLineEdit:focus { border-color:#43A047; }");
        return e;
    };

    m_usernameEdit = makeInput();
    m_usernameEdit->setPlaceholderText("Kullanıcı adınız");
    form->addRow(makeLabel("Kullanıcı Adınız:"), m_usernameEdit);

    m_serverIpEdit = makeInput();
    m_serverIpEdit->setPlaceholderText("0.0.0.0");
    m_serverIpEdit->setText("192.168.1.1");
    form->addRow(makeLabel("Sunucu IP'si:"), m_serverIpEdit);

    m_passwordEdit = makeInput();
    m_passwordEdit->setPlaceholderText("Şifreniz");
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    form->addRow(makeLabel("Şifre:"), m_passwordEdit);

    cardLay->addLayout(form);
    cardLay->addSpacing(8);

    // ── Buttons ──────────────────────────────────────────────
    auto* btnRow = new QHBoxLayout();
    btnRow->setSpacing(12);

    m_registerBtn = new QPushButton("Kayıt Ol", card);
    m_registerBtn->setFixedHeight(44);
    m_registerBtn->setCursor(Qt::PointingHandCursor);
    m_registerBtn->setStyleSheet(
        "QPushButton { background:#424242; color:white; border:none;"
        "border-radius:22px; font-size:14px; font-weight:bold; }"
        "QPushButton:hover { background:#212121; }"
        "QPushButton:disabled { background:#BDBDBD; }");

    m_loginBtn = new QPushButton("Giriş Yap", card);
    m_loginBtn->setFixedHeight(44);
    m_loginBtn->setCursor(Qt::PointingHandCursor);
    m_loginBtn->setStyleSheet(
        "QPushButton { background:#BDBDBD; color:#424242; border:none;"
        "border-radius:22px; font-size:14px; font-weight:bold; }"
        "QPushButton:hover { background:#9E9E9E; color:white; }"
        "QPushButton:disabled { background:#E0E0E0; color:#9E9E9E; }");

    btnRow->addWidget(m_registerBtn);
    btnRow->addWidget(m_loginBtn);
    cardLay->addLayout(btnRow);

    root->addWidget(card);
    root->addSpacing(14);

    // Status below card
    m_statusLabel = new QLabel("", this);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setWordWrap(true);
    m_statusLabel->setStyleSheet("color:#9E9E9E; font-size:11px; background:transparent;");
    root->addWidget(m_statusLabel);
    root->addStretch();

    connect(m_registerBtn,  &QPushButton::clicked,      this, &LoginWindow::onRegisterClicked);
    connect(m_loginBtn,     &QPushButton::clicked,      this, &LoginWindow::onLoginClicked);
    connect(m_passwordEdit, &QLineEdit::returnPressed,  this, &LoginWindow::onLoginClicked);
}

LoginWindow::~LoginWindow() {
    if (m_client) {
        m_client->stop();
        m_client->wait(2000);
        delete m_client;
    }
}

void LoginWindow::setFormEnabled(bool on) {
    m_usernameEdit->setEnabled(on);
    m_serverIpEdit->setEnabled(on);
    m_passwordEdit->setEnabled(on);
    m_registerBtn->setEnabled(on);
    m_loginBtn->setEnabled(on);
}

void LoginWindow::setStatus(const QString& msg, bool isError) {
    m_statusLabel->setStyleSheet(
        QString("background:transparent; font-size:11px; color:%1;")
            .arg(isError ? "#E53935" : "#9E9E9E"));
    m_statusLabel->setText(msg);
}

bool LoginWindow::tryConnect(bool isRegister) {
    QString ip   = m_serverIpEdit->text().trimmed();
    QString user = m_usernameEdit->text().trimmed();
    QString pass = m_passwordEdit->text();

    if (ip.isEmpty())   { setStatus("Sunucu IP adresi girin.", true); return false; }
    if (user.isEmpty()) { setStatus("Kullanıcı adı boş olamaz.", true); return false; }
    if (user.size() > 32) { setStatus("Kullanıcı adı en fazla 32 karakter.", true); return false; }
    if (pass.isEmpty()) { setStatus("Şifre boş olamaz.", true); return false; }

    setStatus(isRegister ? "Kayıt yapılıyor..." : "Bağlanılıyor...");
    setFormEnabled(false);

    if (m_client) {
        m_client->stop();
        m_client->wait(2000);
        delete m_client;
        m_client = nullptr;
    }

    m_client = new SocketClient(this);
    connect(m_client, &SocketClient::authResult,
            this, &LoginWindow::onAuthResult, Qt::QueuedConnection);
    connect(m_client, &SocketClient::connectionLost,
            this, &LoginWindow::onConnectionLost, Qt::QueuedConnection);

    if (!m_client->connectToServer(ip, 54321)) {
        setStatus("Sunucuya bağlanılamadı.", true);
        setFormEnabled(true);
        delete m_client;
        m_client = nullptr;
        return false;
    }

    m_isRegister = isRegister;
    m_client->start();

    if (isRegister)
        m_client->sendRegister(user, pass);
    else
        m_client->sendLogin(user, pass);

    return true;
}

void LoginWindow::onRegisterClicked() { tryConnect(true); }
void LoginWindow::onLoginClicked()    { tryConnect(false); }

void LoginWindow::onAuthResult(bool success, QString peerId, QString token, QString errorMsg) {
    if (!success) {
        setFormEnabled(true);
        setStatus(errorMsg, true);
        return;
    }

    QString username = m_usernameEdit->text().trimmed();

    auto* lobby = new PeerLobbyWindow(m_client, username, peerId, token);
    m_client->setParent(nullptr);
    m_client = nullptr;

    connect(lobby, &QObject::destroyed, this, &QWidget::show);
    lobby->show();
    hide();
}

void LoginWindow::onConnectionLost() {
    setFormEnabled(true);
    setStatus("Sunucu bağlantısı kesildi.", true);
}
