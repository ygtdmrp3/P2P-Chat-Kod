#pragma once

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QList>
#include <QPair>
#include <QByteArray>

class SocketClient;

class PeerLobbyWindow : public QWidget {
    Q_OBJECT

public:
    PeerLobbyWindow(SocketClient* client, const QString& myUsername,
                    const QString& myPeerId, const QString& token,
                    QWidget* parent = nullptr);
    ~PeerLobbyWindow() override;

protected:
    void closeEvent(QCloseEvent* e) override;

private slots:
    void onStartChat();
    void onCopyClicked();
    void onIncomingMessage(QString senderPeerId, QString message);
    void onIncomingPhoto(QString senderPeerId, QString filename, QByteArray data);
    void onConnectRequested(QString senderPeerId, QString senderUsername);
    void onConnectionLost();
    void onConnectAcked(QString targetId, QString targetUsername);
    void onServerInfo(QString message);

private:
    void openChatWith(const QString& targetId, const QString& targetUsername = "");

    SocketClient* m_client;
    QString       m_myUsername;
    QString       m_myPeerId;
    QString       m_token;

    QLineEdit*    m_targetEdit;
    QPushButton*  m_startBtn;
    QLabel*       m_statusLabel;

    // Buffer for messages received before chat window opens
    struct PendingMsg {
        QString sender;
        QString text;
        bool    isPhoto;
        QString filename;
        QByteArray photoData;
    };
    QList<PendingMsg> m_pending;
};
