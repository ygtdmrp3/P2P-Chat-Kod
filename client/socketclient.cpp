#include "socketclient.h"

#include <QString>
#include <QByteArray>

SocketClient::SocketClient(QObject* parent) : QThread(parent) {}

SocketClient::~SocketClient() {
    stop();
    wait(3000);
}

void SocketClient::stop() {
    m_active = false;
    std::lock_guard<std::mutex> lk(m_sendMx);
    if (m_sock != INVALID_SOCKET) {
        closesocket(m_sock);   // unblocks blocking recv() in run()
        m_sock = INVALID_SOCKET;
    }
}

bool SocketClient::connectToServer(const QString& host, int port) {
    m_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_sock == INVALID_SOCKET)
        return false;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port   = htons((u_short)port);

    std::string h = host.toStdString();
    if (inet_pton(AF_INET, h.c_str(), &addr.sin_addr) != 1) {
        closesocket(m_sock);
        m_sock = INVALID_SOCKET;
        return false;
    }

    if (::connect(m_sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        closesocket(m_sock);
        m_sock = INVALID_SOCKET;
        return false;
    }

    m_active = true;
    return true;
}

bool SocketClient::doSendPacket(uint32_t type, const std::vector<char>& payload) {
    std::lock_guard<std::mutex> lk(m_sendMx);
    if (m_sock == INVALID_SOCKET) return false;
    return sendPacket(m_sock, type, payload);
}

void SocketClient::sendLogin(const QString& username, const QString& password) {
    auto p = packFields({username.toStdString(), password.toStdString()});
    doSendPacket(PKT_LOGIN, p);
}

void SocketClient::sendRegister(const QString& username, const QString& password) {
    auto p = packFields({username.toStdString(), password.toStdString()});
    doSendPacket(PKT_REGISTER, p);
}

void SocketClient::sendMessage(const QString& targetPeerId, const QString& token,
                               const QString& message) {
    auto p = packFields({targetPeerId.toStdString(),
                         token.toStdString(),
                         message.toStdString()});
    doSendPacket(PKT_MSG_SEND, p);
}

void SocketClient::sendPhoto(const QString& targetPeerId, const QString& token,
                             const QString& filename, const QByteArray& data) {
    // Header fields
    auto hdr = packFields({targetPeerId.toStdString(),
                           token.toStdString(),
                           filename.toStdString()});
    // Append raw photo bytes
    hdr.insert(hdr.end(), data.constData(), data.constData() + data.size());
    doSendPacket(PKT_PHOTO_SEND, hdr);
}

void SocketClient::sendConnectRequest(const QString& targetPeerId, const QString& token) {
    auto p = packFields({targetPeerId.toStdString(), token.toStdString()});
    doSendPacket(PKT_CONNECT_REQ, p);
}

void SocketClient::sendDisconnect(const QString& token) {
    auto p = packFields({token.toStdString()});
    doSendPacket(PKT_DISCONNECT, p);
}

void SocketClient::run() {
    uint32_t type;
    std::vector<char> payload;
    std::vector<std::string> fields;

    while (m_active) {
        if (!recvPacket(m_sock, type, payload)) {
            if (m_active)
                emit connectionLost();
            break;
        }

        switch (type) {
        case PKT_AUTH_OK: {
            unpackFields(payload.data(), payload.size(), 2, fields);
            if (fields.size() < 2) break;
            emit authResult(true, QString::fromStdString(fields[0]),
                            QString::fromStdString(fields[1]), "");
            break;
        }
        case PKT_AUTH_FAIL: {
            unpackFields(payload.data(), payload.size(), 1, fields);
            QString msg = fields.empty() ? "Giris basarisiz." : QString::fromStdString(fields[0]);
            emit authResult(false, "", "", msg);
            break;
        }
        case PKT_MSG_RECV: {
            unpackFields(payload.data(), payload.size(), 2, fields);
            if (fields.size() < 2) break;
            emit messageReceived(QString::fromStdString(fields[0]),
                                 QString::fromStdString(fields[1]));
            break;
        }
        case PKT_PHOTO_RECV: {
            size_t off = unpackFields(payload.data(), payload.size(), 2, fields);
            if (fields.size() < 2) break;
            QByteArray photoData(payload.data() + off,
                                 (int)(payload.size() - off));
            emit photoReceived(QString::fromStdString(fields[0]),
                               QString::fromStdString(fields[1]),
                               photoData);
            break;
        }
        case PKT_CONNECT_REQ: {
            unpackFields(payload.data(), payload.size(), 2, fields);
            QString pid  = fields.size() > 0 ? QString::fromStdString(fields[0]) : "";
            QString name = fields.size() > 1 ? QString::fromStdString(fields[1]) : pid;
            emit connectRequested(pid, name);
            break;
        }
        case PKT_CONNECT_ACK: {
            unpackFields(payload.data(), payload.size(), 2, fields);
            QString pid  = fields.size() > 0 ? QString::fromStdString(fields[0]) : "";
            QString name = fields.size() > 1 ? QString::fromStdString(fields[1]) : pid;
            emit connectAcked(pid, name);
            break;
        }
        case PKT_SERVER_INFO: {
            unpackFields(payload.data(), payload.size(), 1, fields);
            if (!fields.empty())
                emit serverInfo(QString::fromStdString(fields[0]));
            break;
        }
        default:
            break;
        }
    }

    m_active = false;
}
