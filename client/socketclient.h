#pragma once

#include "protocol.h"

#include <QThread>
#include <QString>
#include <QByteArray>
#include <atomic>
#include <mutex>

class SocketClient : public QThread {
    Q_OBJECT

public:
    explicit SocketClient(QObject* parent = nullptr);
    ~SocketClient() override;

    // Connect socket and start reading thread.
    // Returns true on success.
    bool connectToServer(const QString& host, int port);

    // Closes the socket — unblocks the blocking recv in run() and stops the thread.
    void stop();

    // These are thread-safe; can be called from the main thread.
    void sendLogin(const QString& username, const QString& password);
    void sendRegister(const QString& username, const QString& password);
    void sendMessage(const QString& targetPeerId, const QString& token, const QString& message);
    void sendPhoto(const QString& targetPeerId, const QString& token,
                   const QString& filename, const QByteArray& data);
    void sendConnectRequest(const QString& targetPeerId, const QString& token);
    void sendDisconnect(const QString& token);

signals:
    void authResult(bool success, QString peerId, QString token, QString errorMsg);
    void messageReceived(QString senderPeerId, QString message);
    void photoReceived(QString senderPeerId, QString filename, QByteArray data);
    void serverInfo(QString message);
    void connectRequested(QString senderPeerId, QString senderUsername);
    void connectAcked(QString targetPeerId, QString targetUsername);
    void connectionLost();

protected:
    void run() override;

private:
    bool doSendPacket(uint32_t type, const std::vector<char>& payload);

    SOCKET             m_sock   = INVALID_SOCKET;
    std::atomic<bool>  m_active { false };
    std::mutex         m_sendMx;
};
