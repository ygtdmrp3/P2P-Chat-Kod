#pragma once

// Include winsock2 before anything else to avoid windows.h conflict
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <winsock2.h>
#include <ws2tcpip.h>

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <initializer_list>

typedef SOCKET sock_t;

enum PacketType : uint32_t {
    PKT_REGISTER    = 1,
    PKT_LOGIN       = 2,
    PKT_AUTH_OK     = 3,
    PKT_AUTH_FAIL   = 4,
    PKT_MSG_SEND    = 5,
    PKT_MSG_RECV    = 6,
    PKT_PHOTO_SEND  = 7,
    PKT_PHOTO_RECV  = 8,
    PKT_DISCONNECT  = 9,
    PKT_SERVER_INFO  = 10,
    PKT_CONNECT_REQ  = 11,
    PKT_CONNECT_ACK  = 12,
};

#pragma pack(push, 1)
struct PacketHeader {
    uint32_t type;
    uint32_t length;
};
#pragma pack(pop)

inline bool sendAll(sock_t s, const char* buf, int len) {
    int sent = 0;
    while (sent < len) {
        int n = ::send(s, buf + sent, len - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

inline bool recvAll(sock_t s, char* buf, int len) {
    int got = 0;
    while (got < len) {
        int n = ::recv(s, buf + got, len - got, 0);
        if (n <= 0) return false;
        got += n;
    }
    return true;
}

inline bool sendPacket(sock_t s, uint32_t type, const std::vector<char>& payload) {
    PacketHeader hdr;
    hdr.type   = htonl(type);
    hdr.length = htonl((uint32_t)payload.size());
    if (!sendAll(s, reinterpret_cast<const char*>(&hdr), (int)sizeof(hdr))) return false;
    if (!payload.empty())
        if (!sendAll(s, payload.data(), (int)payload.size())) return false;
    return true;
}

inline bool recvPacket(sock_t s, uint32_t& type, std::vector<char>& payload) {
    PacketHeader hdr;
    if (!recvAll(s, reinterpret_cast<char*>(&hdr), (int)sizeof(hdr))) return false;
    type = ntohl(hdr.type);
    uint32_t len = ntohl(hdr.length);
    if (len > 20u * 1024u * 1024u) return false;
    payload.resize(len);
    if (len > 0 && !recvAll(s, payload.data(), (int)len)) return false;
    return true;
}

inline std::vector<char> packFields(std::initializer_list<std::string> fields) {
    std::vector<char> buf;
    for (const auto& f : fields) {
        buf.insert(buf.end(), f.begin(), f.end());
        buf.push_back('\0');
    }
    return buf;
}

inline size_t unpackFields(const char* data, size_t len, int count,
                            std::vector<std::string>& out) {
    out.clear();
    size_t pos = 0;
    for (int i = 0; i < count && pos < len; i++) {
        const char* nul = (const char*)memchr(data + pos, '\0', len - pos);
        if (!nul) {
            out.emplace_back(data + pos, len - pos);
            return len;
        }
        out.emplace_back(data + pos, nul);
        pos = (size_t)(nul - data) + 1;
    }
    return pos;
}
