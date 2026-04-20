#include "peerlobbywindow.h"
#include "socketclient.h"
#include "chatwindow.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QApplication>
#include <QClipboard>
#include <QGraphicsDropShadowEffect>
#include <QCloseEvent>

PeerLobbyWindow::PeerLobbyWindow(SocketClient* client, const QString& myUsername,
                                 const QString& myPeerId, const QString& token,
                                 QWidget* parent)
    : QWidget(parent)
    , m_client(client)
    , m_myUsername(myUsername)
    , m_myPeerId(myPeerId)
    , m_token(token)
{
    setWindowTitle("P2P Chat - Bağlantı");
    setFixedSize(440, 500);
    // Arka plan rengi sadece bu widget'a uygula
    setStyleSheet("PeerLobbyWindow { background:#EBEBEB; }");
    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor("#EBEBEB"));
    setPalette(pal);
    setAutoFillBackground(true);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(32, 28, 32, 24);
    root->setSpacing(0);

    // ── Logo + başlık ─────────────────────────────────────────
    auto* header = new QHBoxLayout();
    header->setSpacing(12);

    auto* logo = new QLabel("P2P", this);
    logo->setFixedSize(42, 42);
    logo->setAlignment(Qt::AlignCenter);
    logo->setStyleSheet(
        "QLabel { background:#43A047; color:white; font-weight:bold;"
        "font-size:13px; border-radius:10px; }");
    header->addWidget(logo);

    auto* title = new QLabel("P2P Chat v1.0", this);
    title->setStyleSheet(
        "QLabel { font-size:22px; font-weight:bold; color:#212121; background:transparent; }");
    header->addWidget(title);
    header->addStretch();

    root->addLayout(header);
    root->addSpacing(18);

    // ── Beyaz kart ───────────────────────────────────────────
    auto* card = new QFrame(this);
    card->setObjectName("mainCard");
    // #mainCard seçici sadece bu widget'a uygulanır, alt QFrame'lere cascade olmaz
    card->setStyleSheet(
        "QFrame#mainCard { background:white; border-radius:12px; border:none; }");

    auto* shadow = new QGraphicsDropShadowEffect(card);
    shadow->setBlurRadius(20);
    shadow->setOffset(0, 2);
    shadow->setColor(QColor(0, 0, 0, 30));
    card->setGraphicsEffect(shadow);

    auto* cardLay = new QVBoxLayout(card);
    cardLay->setContentsMargins(24, 20, 24, 20);
    cardLay->setSpacing(10);

    // -- "Peer ID'niz" başlık etiketi --
    auto* peerSectionLbl = new QLabel("Peer ID'niz", card);
    peerSectionLbl->setStyleSheet(
        "QLabel { color:#757575; font-size:12px; background:transparent; }");
    cardLay->addWidget(peerSectionLbl);

    // -- Peer ID kutusu (ayrı QFrame — object name ile cascade'den korundu) --
    auto* peerIdBox = new QFrame(card);
    peerIdBox->setObjectName("peerIdBox");
    peerIdBox->setStyleSheet(
        "QFrame#peerIdBox { background:#F1F8E9; border:1.5px solid #A5D6A7; border-radius:8px; }");
    peerIdBox->setFixedHeight(50);

    auto* peerIdLay = new QHBoxLayout(peerIdBox);
    peerIdLay->setContentsMargins(14, 0, 10, 0);
    peerIdLay->setSpacing(8);

    auto* peerIdLabel = new QLabel(myPeerId, peerIdBox);
    peerIdLabel->setStyleSheet(
        "QLabel { font-size:22px; font-weight:bold; color:#2E7D32;"
        "font-family:Consolas,Courier New,monospace; background:transparent; }");
    peerIdLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    peerIdLay->addWidget(peerIdLabel, 1);

    auto* copyBtn = new QPushButton("Kopyala", peerIdBox);
    copyBtn->setFixedSize(72, 30);
    copyBtn->setCursor(Qt::PointingHandCursor);
    copyBtn->setStyleSheet(
        "QPushButton { background:#43A047; color:white; border:none;"
        "border-radius:6px; font-size:11px; font-weight:bold; }"
        "QPushButton:hover { background:#388E3C; }");
    peerIdLay->addWidget(copyBtn);

    cardLay->addWidget(peerIdBox);

    auto* hint = new QLabel("Bu ID'yi karşı tarafla paylaşın.", card);
    hint->setStyleSheet(
        "QLabel { color:#9E9E9E; font-size:11px; background:transparent; }");
    cardLay->addWidget(hint);

    // -- Ayırıcı çizgi --
    auto* line = new QFrame(card);
    line->setObjectName("divider");
    line->setFixedHeight(1);
    line->setStyleSheet("QFrame#divider { background:#EEEEEE; border:none; }");
    cardLay->addSpacing(4);
    cardLay->addWidget(line);
    cardLay->addSpacing(4);

    // -- Hedef Peer ID --
    auto* targetLbl = new QLabel("Hedef Peer ID:", card);
    targetLbl->setStyleSheet(
        "QLabel { color:#424242; font-size:13px; background:transparent; }");
    cardLay->addWidget(targetLbl);

    m_targetEdit = new QLineEdit(card);
    m_targetEdit->setPlaceholderText("Karşı tarafın Peer ID'si  (örn: AB3K9X)");
    m_targetEdit->setFixedHeight(42);
    m_targetEdit->setStyleSheet(
        "QLineEdit { background:white; border:1.5px solid #E0E0E0;"
        "border-radius:8px; padding:0 12px; font-size:13px; color:#212121; }"
        "QLineEdit:focus { border-color:#43A047; }");
    cardLay->addWidget(m_targetEdit);

    // -- Sohbet Başlat butonu --
    m_startBtn = new QPushButton("Sohbet Başlat", card);
    m_startBtn->setFixedHeight(46);
    m_startBtn->setCursor(Qt::PointingHandCursor);
    m_startBtn->setStyleSheet(
        "QPushButton { background:#43A047; color:white; border:none;"
        "border-radius:23px; font-size:14px; font-weight:bold; }"
        "QPushButton:hover { background:#388E3C; }"
        "QPushButton:pressed { background:#2E7D32; }"
        "QPushButton:disabled { background:#BDBDBD; }");
    cardLay->addSpacing(2);
    cardLay->addWidget(m_startBtn);

    root->addWidget(card);
    root->addSpacing(12);

    // -- Durum etiketi (kart altı) --
    m_statusLabel = new QLabel("", this);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setWordWrap(true);
    m_statusLabel->setStyleSheet(
        "QLabel { color:#9E9E9E; font-size:11px; background:transparent; }");
    root->addWidget(m_statusLabel);
    root->addStretch();

    connect(m_startBtn,   &QPushButton::clicked,      this, &PeerLobbyWindow::onStartChat);
    connect(copyBtn,      &QPushButton::clicked,      this, &PeerLobbyWindow::onCopyClicked);
    connect(m_targetEdit, &QLineEdit::returnPressed,  this, &PeerLobbyWindow::onStartChat);

    connect(m_client, &SocketClient::messageReceived,
            this, &PeerLobbyWindow::onIncomingMessage,  Qt::QueuedConnection);
    connect(m_client, &SocketClient::photoReceived,
            this, &PeerLobbyWindow::onIncomingPhoto,    Qt::QueuedConnection);
    connect(m_client, &SocketClient::connectRequested,
            this, &PeerLobbyWindow::onConnectRequested, Qt::QueuedConnection);
    connect(m_client, &SocketClient::connectionLost,
            this, &PeerLobbyWindow::onConnectionLost,   Qt::QueuedConnection);
    connect(m_client, &SocketClient::connectAcked,
            this, &PeerLobbyWindow::onConnectAcked,     Qt::QueuedConnection);
    connect(m_client, &SocketClient::serverInfo,
            this, &PeerLobbyWindow::onServerInfo,       Qt::QueuedConnection);
}

PeerLobbyWindow::~PeerLobbyWindow() {
    if (m_client) {
        m_client->stop();
        m_client->wait(2000);
        delete m_client;
        m_client = nullptr;
    }
}

void PeerLobbyWindow::closeEvent(QCloseEvent* e) { e->accept(); }

void PeerLobbyWindow::onCopyClicked() {
    QApplication::clipboard()->setText(m_myPeerId);
    m_statusLabel->setStyleSheet(
        "QLabel { color:#43A047; font-size:11px; background:transparent; }");
    m_statusLabel->setText("Peer ID panoya kopyalandı.");
}

void PeerLobbyWindow::onStartChat() {
    QString target = m_targetEdit->text().trimmed().toUpper();
    if (target.isEmpty()) {
        m_statusLabel->setStyleSheet(
            "QLabel { color:#E53935; font-size:11px; background:transparent; }");
        m_statusLabel->setText("Lütfen hedef Peer ID girin.");
        return;
    }
    if (target == m_myPeerId) {
        m_statusLabel->setStyleSheet(
            "QLabel { color:#E53935; font-size:11px; background:transparent; }");
        m_statusLabel->setText("Kendinizle sohbet edemezsiniz.");
        return;
    }
    m_startBtn->setEnabled(false);
    m_statusLabel->setStyleSheet(
        "QLabel { color:#9E9E9E; font-size:11px; background:transparent; }");
    m_statusLabel->setText("Bağlanılıyor...");
    m_client->sendConnectRequest(target, m_token);
}

void PeerLobbyWindow::openChatWith(const QString& targetId, const QString& targetUsername) {
    auto* chat = new ChatWindow(m_client, m_myUsername, m_myPeerId, m_token, targetId, targetUsername);

    for (const auto& msg : m_pending) {
        if (!msg.isPhoto)
            chat->addPendingMessage(msg.sender, msg.text);
        else
            chat->addPendingPhoto(msg.sender, msg.filename, msg.photoData);
    }
    m_pending.clear();

    m_client->setParent(nullptr);
    m_client = nullptr;

    chat->show();
    hide();
}

void PeerLobbyWindow::onConnectRequested(QString senderPeerId, QString senderUsername) {
    openChatWith(senderPeerId, senderUsername);
}

void PeerLobbyWindow::onIncomingMessage(QString senderPeerId, QString message) {
    m_pending.append({ senderPeerId, message, false, "", {} });
    m_targetEdit->setText(senderPeerId);
    m_statusLabel->setStyleSheet(
        "QLabel { color:#43A047; font-weight:bold; font-size:11px; background:transparent; }");
    m_statusLabel->setText("'" + senderPeerId + "' mesaj gönderdi — Sohbet Başlat'a tıklayın.");
    m_startBtn->setStyleSheet(
        "QPushButton { background:#2E7D32; color:white; border:none;"
        "border-radius:23px; font-size:14px; font-weight:bold; }"
        "QPushButton:hover { background:#1B5E20; }");
}

void PeerLobbyWindow::onIncomingPhoto(QString senderPeerId, QString filename, QByteArray data) {
    m_pending.append({ senderPeerId, "", true, filename, data });
    m_targetEdit->setText(senderPeerId);
    m_statusLabel->setStyleSheet(
        "QLabel { color:#43A047; font-weight:bold; font-size:11px; background:transparent; }");
    m_statusLabel->setText("'" + senderPeerId + "' fotoğraf gönderdi — Sohbet Başlat'a tıklayın.");
}

void PeerLobbyWindow::onConnectionLost() {
    m_statusLabel->setStyleSheet(
        "QLabel { color:#E53935; font-size:11px; background:transparent; }");
    m_statusLabel->setText("Sunucu bağlantısı kesildi.");
    m_startBtn->setEnabled(false);
}

void PeerLobbyWindow::onConnectAcked(QString targetId, QString targetUsername) {
    if (m_targetEdit->text().trimmed().toUpper() == targetId && m_client) {
        openChatWith(targetId, targetUsername);
    }
}

void PeerLobbyWindow::onServerInfo(QString message) {
    m_statusLabel->setStyleSheet(
        "QLabel { color:#E53935; font-size:11px; background:transparent; }");
    m_statusLabel->setText(message);
    m_startBtn->setEnabled(true);
}
