#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#pragma comment(lib, "ws2_32.lib")

#include "protocol.h"
#include "auth.h"

#include <iostream>
#include <string>
#include <map>
#include <mutex>
#include <thread>
#include <sstream>
#include <random>
#include <atomic>
#include <algorithm>

#define SERVER_PORT   54321
#define MAX_PHOTO_SZ  (10 * 1024 * 1024)

struct Session {
    SOCKET      sock;
    std::string token;
    std::string username;
};

static std::map<std::string, Session> g_sessions;
static std::mutex                     g_sessionsMx;
static Auth*                          g_auth = nullptr;

static std::string genPeerId() {
    static const char chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    static std::mt19937 rng(std::random_device{}());
    static std::uniform_int_distribution<int> dist(0, 35);

    std::string id;
    id.reserve(6);
    for (int i = 0; i < 6; i++)
        id += chars[dist(rng)];
    return id;
}

static std::string genToken() {
    static std::mt19937 rng(std::random_device{}());
    static std::uniform_int_distribution<uint32_t> dist;

    std::ostringstream oss;
    oss << std::hex;
    for (int i = 0; i < 4; i++)
        oss << dist(rng);
    return oss.str();
}

// Returns the peerId whose token matches, or empty string.
static std::string tokenToPeer(const std::string& token) {
    std::lock_guard<std::mutex> lk(g_sessionsMx);
    for (const auto& [pid, s] : g_sessions)
        if (s.token == token) return pid;
    return "";
}

static void removeSession(const std::string& peerId) {
    std::lock_guard<std::mutex> lk(g_sessionsMx);
    g_sessions.erase(peerId);
}

// Forward a packet to a peer. Returns false if peer not found.
static bool forwardTo(const std::string& targetPeerId, uint32_t type,
                      const std::vector<char>& payload) {
    std::lock_guard<std::mutex> lk(g_sessionsMx);
    auto it = g_sessions.find(targetPeerId);
    if (it == g_sessions.end()) return false;
    return sendPacket(it->second.sock, type, payload);
}

static void handleClient(SOCKET cs) {
    std::string myPeerId;

    auto cleanup = [&]() {
        if (!myPeerId.empty()) {
            removeSession(myPeerId);
            std::cout << "DEBUG: " << myPeerId << " disconnected." << std::endl;
        }
        closesocket(cs);
    };

    // auth baslangici
    uint32_t type;
    std::vector<char> payload;
    std::vector<std::string> fields;

    if (!recvPacket(cs, type, payload)) {
        cleanup();
        return;
    }

    if (type != PKT_LOGIN && type != PKT_REGISTER) {
        cleanup();
        return;
    }

    unpackFields(payload.data(), payload.size(), 2, fields);
    if (fields.size() < 2) { cleanup(); return; }

    const std::string& username = fields[0];
    const std::string& password = fields[1];

    if (username.empty() || username.size() > 32 || password.empty()) {
        auto p = packFields({"Gecersiz kullanici adi veya sifre."});
        sendPacket(cs, PKT_AUTH_FAIL, p);
        cleanup();
        return;
    }

    if (type == PKT_REGISTER) {
        if (!g_auth->registerUser(username, password)) {
            auto p = packFields({"Bu kullanici adi zaten alinmis."});
            sendPacket(cs, PKT_AUTH_FAIL, p);
            cleanup();
            return;
        }
        std::cout << "INFO: Yeni kayit. K.Adi: " << username << std::endl;
    } else {
        if (!g_auth->verifyUser(username, password)) {
            auto p = packFields({"Kullanici adi veya sifre yanlis."});
            sendPacket(cs, PKT_AUTH_FAIL, p);
            cleanup();
            return;
        }
    }

    // Generate unique Peer ID and session token
    {
        std::lock_guard<std::mutex> lk(g_sessionsMx);
        do { myPeerId = genPeerId(); } while (g_sessions.count(myPeerId));
        std::string tok = genToken();
        g_sessions[myPeerId] = { cs, tok, username };
        auto p = packFields({myPeerId, tok});
        sendPacket(cs, PKT_AUTH_OK, p);
    }
    std::cout << "AUTH_OK: " << username << " baglandi. (ID: " << myPeerId << ")" << std::endl;

    // sonsuz islem dongusu
    while (true) {
        if (!recvPacket(cs, type, payload)) break;

        if (type == PKT_MSG_SEND) {
            size_t off = unpackFields(payload.data(), payload.size(), 3, fields);
            if (fields.size() < 3) continue;

            const std::string& target  = fields[0];
            const std::string& token   = fields[1];
            const std::string& message = fields[2];

            if (tokenToPeer(token) != myPeerId) {
                auto p = packFields({"Oturum gecersiz."});
                sendPacket(cs, PKT_SERVER_INFO, p);
                continue;
            }

            auto fwd = packFields({myPeerId, message});
            if (!forwardTo(target, PKT_MSG_RECV, fwd)) {
                auto p = packFields({"Hedef peer bulunamadi: " + target});
                sendPacket(cs, PKT_SERVER_INFO, p);
            }

        } else if (type == PKT_PHOTO_SEND) {
            size_t off = unpackFields(payload.data(), payload.size(), 3, fields);
            if (fields.size() < 3) continue;

            const std::string& target   = fields[0];
            const std::string& token    = fields[1];
            const std::string& filename = fields[2];

            if (tokenToPeer(token) != myPeerId) {
                auto p = packFields({"Oturum gecersiz."});
                sendPacket(cs, PKT_SERVER_INFO, p);
                continue;
            }

            size_t photoLen = payload.size() - off;
            if (photoLen > (size_t)MAX_PHOTO_SZ) {
                auto p = packFields({"Dosya cok buyuk (max 10MB)."});
                sendPacket(cs, PKT_SERVER_INFO, p);
                continue;
            }

            // Build: senderPeerId \0 filename \0 [binary]
            auto hdr = packFields({myPeerId, filename});
            std::vector<char> fwd(hdr);
            if (photoLen > 0)
                fwd.insert(fwd.end(),
                           payload.data() + off,
                           payload.data() + payload.size());

            if (!forwardTo(target, PKT_PHOTO_RECV, fwd)) {
                auto p = packFields({"Hedef peer bulunamadi: " + target});
                sendPacket(cs, PKT_SERVER_INFO, p);
            } else {
                printf("FWD: Photo sent %s => %s (%zu bytes)\\n", myPeerId.c_str(), target.c_str(), photoLen);
            }

        } else if (type == PKT_CONNECT_REQ) {
            unpackFields(payload.data(), payload.size(), 2, fields);
            if (fields.size() < 2) continue;

            const std::string& target = fields[0];
            const std::string& token  = fields[1];

            if (tokenToPeer(token) != myPeerId) {
                auto p = packFields({"Oturum gecersiz."});
                sendPacket(cs, PKT_SERVER_INFO, p);
                continue;
            }

            // Tek lock içinde hem bilgileri topla hem gönder (deadlock riski yok)
            std::string senderUser, targetUser;
            SOCKET targetSock = INVALID_SOCKET;
            {
                std::lock_guard<std::mutex> lk(g_sessionsMx);
                auto si = g_sessions.find(myPeerId);
                if (si != g_sessions.end()) senderUser = si->second.username;
                auto ti = g_sessions.find(target);
                if (ti != g_sessions.end()) {
                    targetSock = ti->second.sock;
                    targetUser = ti->second.username;
                }
            }

            if (targetSock == INVALID_SOCKET) {
                auto p = packFields({"Hedef peer bulunamadi: " + target});
                sendPacket(cs, PKT_SERVER_INFO, p);
            } else {
                // B'ye: A'nın peerId + adı
                sendPacket(targetSock, PKT_CONNECT_REQ, packFields({myPeerId, senderUser}));
                // A'ya ACK: B'nin peerId + adı
                sendPacket(cs, PKT_CONNECT_ACK, packFields({target, targetUser}));
            }

        } else if (type == PKT_DISCONNECT) {
            break;
        }
    }

    cleanup();
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cerr << "WSAStartup basarisiz.\n";
        return 1;
    }

    g_auth = new Auth("users.dat");

    SOCKET listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSock == INVALID_SOCKET) {
        std::cerr << "Socket olusturulamadi: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    int opt = 1;
    setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(SERVER_PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(listenSock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        std::cerr << "Bind basarisiz: " << WSAGetLastError() << "\n";
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }

    if (listen(listenSock, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "Listen basarisiz.\n";
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }

    std::cout << "P2P Server Started on port " << SERVER_PORT << std::endl;

    while (true) {
        sockaddr_in caddr{};
        int caddrLen = sizeof(caddr);
        SOCKET cs = accept(listenSock, (sockaddr*)&caddr, &caddrLen);
        if (cs == INVALID_SOCKET) continue;

        char ipbuf[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &caddr.sin_addr, ipbuf, sizeof(ipbuf));
        std::cout << "NETWORK: Gelen baglanti IP: " << ipbuf << std::endl;

        std::thread(handleClient, cs).detach();
    }

    delete g_auth;
    closesocket(listenSock);
    WSACleanup();
    return 0;
}
