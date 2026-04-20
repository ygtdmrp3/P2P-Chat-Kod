#include "chatwindow.h"
#include "socketclient.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QFrame>
#include <QFileDialog>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QPixmap>
#include <QDateTime>
#include <QCloseEvent>
#include <QTimer>
#include <QSizePolicy>
#include <QApplication>

static QLabel* makeAvatar(const QString& letter, QWidget* parent) {
    auto* av = new QLabel(letter.toUpper().left(1), parent);
    av->setFixedSize(40, 40);
    av->setAlignment(Qt::AlignCenter);
    av->setStyleSheet(
        "background:#43A047; color:white; font-weight:bold; font-size:16px;"
        "border-radius:20px;");
    return av;
}

ChatWindow::ChatWindow(SocketClient* client, const QString& myUsername,
                       const QString& myPeerId, const QString& token,
                       const QString& targetPeerId, const QString& targetUsername,
                       QWidget* parent)
    : QMainWindow(parent)
    , m_client(client)
    , m_myUsername(myUsername)
    , m_myPeerId(myPeerId)
    , m_token(token)
    , m_targetPeerId(targetPeerId)
{
    setWindowTitle(QString("P2P Chat | Kullanıcı: %1").arg(myUsername));
    resize(480, 680);
    setMinimumSize(380, 500);

    m_receivedDir = QDir::currentPath() + "/received_photos";
    ensureReceivedDir();


    auto* central = new QWidget(this);
    central->setStyleSheet("background:#EBEBEB;");
    setCentralWidget(central);
    auto* mainLay = new QVBoxLayout(central);
    mainLay->setContentsMargins(0, 0, 0, 0);
    mainLay->setSpacing(0);


    auto* header = new QWidget(central);
    header->setFixedHeight(64);
    header->setStyleSheet("background:white; border-bottom:1px solid #E0E0E0;");
    auto* headerLay = new QHBoxLayout(header);
    headerLay->setContentsMargins(16, 0, 16, 0);
    headerLay->setSpacing(12);

    QString displayName = targetUsername.isEmpty() ? targetPeerId : targetUsername;
    headerLay->addWidget(makeAvatar(displayName, header));

    auto* infoCol = new QVBoxLayout();
    infoCol->setSpacing(2);
    m_headerName = new QLabel(displayName, header);
    m_headerName->setStyleSheet("font-size:15px; font-weight:bold; color:#212121;");
    infoCol->addWidget(m_headerName);

    infoCol->addStretch();

    headerLay->addLayout(infoCol);
    headerLay->addStretch();
    mainLay->addWidget(header);


    m_scrollArea = new QScrollArea(central);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setStyleSheet(
        "QScrollArea { background:#EBEBEB; }"
        "QScrollBar:vertical { background:transparent; width:5px; border:none; }"
        "QScrollBar::handle:vertical { background:#BDBDBD; border-radius:2px; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }");

    m_chatContainer = new QWidget();
    m_chatContainer->setStyleSheet("background:#EBEBEB;");
    m_chatLayout = new QVBoxLayout(m_chatContainer);
    m_chatLayout->setContentsMargins(8, 12, 8, 12);
    m_chatLayout->setSpacing(4);
    m_chatLayout->addStretch();

    m_scrollArea->setWidget(m_chatContainer);
    mainLay->addWidget(m_scrollArea, 1);


    auto* bottomBar = new QWidget(central);
    bottomBar->setFixedHeight(68);
    bottomBar->setStyleSheet("background:white; border-top:1px solid #E0E0E0;");
    auto* bottomLay = new QHBoxLayout(bottomBar);
    bottomLay->setContentsMargins(12, 12, 12, 12);
    bottomLay->setSpacing(8);

    auto* photoBtn = new QPushButton(bottomBar);
    photoBtn->setFixedSize(36, 36);
    photoBtn->setCursor(Qt::PointingHandCursor);
    photoBtn->setToolTip("Fotoğraf gönder");
    photoBtn->setStyleSheet(
        "QPushButton { background:#F5F5F5; border:none; border-radius:18px;"
        "font-size:16px; color:#757575; }"
        "QPushButton:hover { background:#E0E0E0; }");
    photoBtn->setText("📎");
    bottomLay->addWidget(photoBtn);

    m_msgInput = new QLineEdit(bottomBar);
    m_msgInput->setPlaceholderText("Mesajınızı yazın...");
    m_msgInput->setFixedHeight(40);
    m_msgInput->setStyleSheet(
        "QLineEdit { background:#F5F5F5; border:1.5px solid #E0E0E0;"
        "border-radius:20px; padding:0 16px; font-size:13px; color:#212121; }"
        "QLineEdit:focus { border-color:#43A047; background:white; }");
    bottomLay->addWidget(m_msgInput, 1);

    m_sendBtn = new QPushButton("Gönder", bottomBar);
    m_sendBtn->setFixedSize(76, 40);
    m_sendBtn->setCursor(Qt::PointingHandCursor);
    m_sendBtn->setStyleSheet(
        "QPushButton { background:#BDBDBD; color:#424242; border:none;"
        "border-radius:20px; font-size:13px; font-weight:bold; }"
        "QPushButton:hover { background:#9E9E9E; color:white; }");
    bottomLay->addWidget(m_sendBtn);

    mainLay->addWidget(bottomBar);


    connect(m_sendBtn,  &QPushButton::clicked,     this, &ChatWindow::onSendClicked);
    connect(photoBtn,   &QPushButton::clicked,     this, &ChatWindow::onPhotoClicked);
    connect(m_msgInput, &QLineEdit::returnPressed, this, &ChatWindow::onSendClicked);

    connect(m_client, &SocketClient::messageReceived,
            this, &ChatWindow::onMessageReceived, Qt::QueuedConnection);
    connect(m_client, &SocketClient::photoReceived,
            this, &ChatWindow::onPhotoReceived,   Qt::QueuedConnection);
    connect(m_client, &SocketClient::serverInfo,
            this, &ChatWindow::onServerInfo,      Qt::QueuedConnection);
    connect(m_client, &SocketClient::connectionLost,
            this, &ChatWindow::onConnectionLost,  Qt::QueuedConnection);
    connect(m_client, &SocketClient::connectAcked,
            this, &ChatWindow::onConnectAcked,    Qt::QueuedConnection);

    addSystemLine("Sohbet başladı · Peer ID: " + myPeerId);
}

ChatWindow::~ChatWindow() {
    if (m_client) {
        m_client->stop();
        m_client->wait(2000);
        delete m_client;
        m_client = nullptr;
    }
}

void ChatWindow::closeEvent(QCloseEvent* e) {
    if (m_client && m_client->isRunning())
        m_client->sendDisconnect(m_token);
    e->accept();
}

void ChatWindow::ensureReceivedDir() {
    QDir d(m_receivedDir);
    if (!d.exists()) d.mkpath(".");
}

void ChatWindow::scrollToBottom() {
    QTimer::singleShot(30, this, [this]() {
        auto* sb = m_scrollArea->verticalScrollBar();
        sb->setValue(sb->maximum());
    });
}



void ChatWindow::addTextBubble(const QString& text, bool fromMe,
                                const QString& senderLabel) {
    auto* row = new QWidget(m_chatContainer);
    row->setAttribute(Qt::WA_TranslucentBackground);
    auto* rowLay = new QHBoxLayout(row);
    rowLay->setContentsMargins(8, 2, 8, 2);
    rowLay->setSpacing(0);

    auto* col = new QVBoxLayout();
    col->setSpacing(2);

    if (!fromMe && !senderLabel.isEmpty()) {
        auto* sl = new QLabel(senderLabel + ":", row);
        sl->setStyleSheet("color:#757575; font-size:11px;");
        col->addWidget(sl);
    }

    auto* bubble = new QFrame(row);
    auto* bLay   = new QVBoxLayout(bubble);
    bLay->setContentsMargins(12, 8, 12, 6);
    bLay->setSpacing(4);

    auto* textLbl = new QLabel(text, bubble);
    textLbl->setWordWrap(true);
    textLbl->setTextInteractionFlags(Qt::TextSelectableByMouse);
    int maxW = qMax(200, width() - 120);
    textLbl->setMaximumWidth(maxW);

    auto* timeLbl = new QLabel(QDateTime::currentDateTime().toString("HH:mm"), bubble);
    timeLbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    if (fromMe) {
        bubble->setStyleSheet("background:#43A047; border-radius:12px;"
                              "border-bottom-right-radius:3px;");
        textLbl->setStyleSheet("color:white; font-size:13px;");
        timeLbl->setStyleSheet("color:#C8E6C9; font-size:10px;");
    } else {
        bubble->setStyleSheet("background:white; border-radius:12px;"
                              "border-bottom-left-radius:3px;");
        textLbl->setStyleSheet("color:#212121; font-size:13px;");
        timeLbl->setStyleSheet("color:#9E9E9E; font-size:10px;");
    }

    bLay->addWidget(textLbl);
    bLay->addWidget(timeLbl);
    col->addWidget(bubble);

    if (fromMe) {
        rowLay->addStretch();
        rowLay->addLayout(col);
    } else {
        rowLay->addLayout(col);
        rowLay->addStretch();
    }

    m_chatLayout->addWidget(row);
    scrollToBottom();
}

void ChatWindow::addImageBubble(const QByteArray& data, const QString& filename,
                                 bool fromMe, const QString& senderLabel) {
    QPixmap pix;
    if (!pix.loadFromData(data)) {
        addTextBubble("[Fotoğraf okunamadı: " + filename + "]", fromMe, senderLabel);
        return;
    }
    QPixmap scaled = pix.scaledToWidth(qMin(pix.width(), 260), Qt::SmoothTransformation);

    // Save to disk
    QString savePath = m_receivedDir + "/" +
                       QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss_") +
                       filename;
    QFile f(savePath);
    if (f.open(QIODevice::WriteOnly)) { f.write(data); f.close(); }

    // Resource key for QTextDocument isn't used here; we embed directly
    auto* row = new QWidget(m_chatContainer);
    row->setAttribute(Qt::WA_TranslucentBackground);
    auto* rowLay = new QHBoxLayout(row);
    rowLay->setContentsMargins(8, 2, 8, 2);

    auto* col = new QVBoxLayout();
    col->setSpacing(2);

    if (!fromMe && !senderLabel.isEmpty()) {
        auto* sl = new QLabel(senderLabel + ":", row);
        sl->setStyleSheet("color:#757575; font-size:11px;");
        col->addWidget(sl);
    }

    auto* bubble = new QFrame(row);
    auto* bLay   = new QVBoxLayout(bubble);
    bLay->setContentsMargins(8, 8, 8, 6);
    bLay->setSpacing(4);

    auto* imgLbl = new QLabel(bubble);
    imgLbl->setPixmap(scaled);
    imgLbl->setFixedSize(scaled.size());
    bLay->addWidget(imgLbl);

    auto* fnLbl = new QLabel(filename, bubble);
    fnLbl->setStyleSheet(QString("font-size:10px; color:%1;")
                             .arg(fromMe ? "#C8E6C9" : "#9E9E9E"));
    bLay->addWidget(fnLbl);

    auto* timeLbl = new QLabel(QDateTime::currentDateTime().toString("HH:mm"), bubble);
    timeLbl->setAlignment(Qt::AlignRight);
    timeLbl->setStyleSheet(QString("font-size:10px; color:%1;")
                               .arg(fromMe ? "#C8E6C9" : "#9E9E9E"));
    bLay->addWidget(timeLbl);

    if (fromMe) {
        bubble->setStyleSheet("background:#43A047; border-radius:12px;"
                              "border-bottom-right-radius:3px;");
        rowLay->addStretch();
        rowLay->addLayout(col);
    } else {
        bubble->setStyleSheet("background:white; border-radius:12px;"
                              "border-bottom-left-radius:3px;");
        rowLay->addLayout(col);
        rowLay->addStretch();
    }
    col->addWidget(bubble);

    m_chatLayout->addWidget(row);

    // Embed the image in the document resource map for future reference
    QString key = QString("photo_%1").arg(m_photoCounter++);
    (void)key;

    scrollToBottom();
}

void ChatWindow::addSystemLine(const QString& text) {
    auto* lbl = new QLabel(text, m_chatContainer);
    lbl->setAlignment(Qt::AlignCenter);
    lbl->setStyleSheet(
        "color:#9E9E9E; font-size:11px; padding:4px 0;");
    m_chatLayout->addWidget(lbl);
}



void ChatWindow::onSendClicked() {
    QString msg = m_msgInput->text().trimmed();
    if (msg.isEmpty()) return;

    m_client->sendMessage(m_targetPeerId, m_token, msg);
    addTextBubble(msg, true);
    m_msgInput->clear();
}

void ChatWindow::onPhotoClicked() {
    QString path = QFileDialog::getOpenFileName(
        this, "Fotoğraf Seç", QString(),
        "Görüntüler (*.png *.jpg *.jpeg *.bmp);;Tüm Dosyalar (*)");
    if (path.isEmpty()) return;

    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return;
    QByteArray data = f.readAll();
    f.close();

    if (data.size() > 10 * 1024 * 1024) {
        addSystemLine("Fotoğraf 10 MB sınırını aşıyor.");
        return;
    }

    QString filename = QFileInfo(path).fileName();
    m_client->sendPhoto(m_targetPeerId, m_token, filename, data);
    addImageBubble(data, filename, true);
}

void ChatWindow::onMessageReceived(QString senderPeerId, QString message) {
    addTextBubble(message, false, senderPeerId);
}

void ChatWindow::onPhotoReceived(QString senderPeerId, QString filename,
                                  QByteArray data) {
    addImageBubble(data, filename, false, senderPeerId);
}

void ChatWindow::onServerInfo(QString message) {
    addSystemLine("⚠ " + message);
}

void ChatWindow::onConnectAcked(QString peerId, QString username) {
    if (peerId != m_targetPeerId || username.isEmpty()) return;
    m_headerName->setText(username);
}

void ChatWindow::onConnectionLost() {
    addSystemLine("Sunucu bağlantısı kesildi.");
    m_sendBtn->setEnabled(false);
}



void ChatWindow::addPendingMessage(const QString& senderPeerId, const QString& text) {
    addTextBubble(text, false, senderPeerId);
}

void ChatWindow::addPendingPhoto(const QString& senderPeerId, const QString& filename,
                                  const QByteArray& data) {
    addImageBubble(data, filename, false, senderPeerId);
}
