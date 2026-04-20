#include "protocol.h"   // winsock2 must be first

#include <QApplication>
#include "loginwindow.h"

int main(int argc, char* argv[]) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    QApplication app(argc, argv);
    app.setApplicationName("P2P Chat");
    app.setStyle("Fusion");

    // Global font
    QFont font("Segoe UI", 10);
    app.setFont(font);

    LoginWindow w;
    w.show();

    int ret = app.exec();
    WSACleanup();
    return ret;
}
